#pragma once
#include "McpProfileValidation.h"
#include <display/core/Controller.h>
#include <display/util/PsramAllocator.h>

namespace mcp::profile_detail {
inline bool snapshot(JsonObject data, const char *key, const Profile &profile) {
    if (profile.phases.size() > 12 || profile.label.length() > 64 || profile.description.length() > 512 ||
        profile.id.length() > 64 || profile.type.length() > 8)
        return false;
    for (const auto &phase : profile.phases)
        if (phase.targets.size() > 5 || phase.name.length() > 48)
            return false;
    JsonDocument doc(&psramAllocator);
    auto obj = doc.to<JsonObject>();
    writeProfile(obj, profile);
    return !doc.overflowed() && measureJson(doc) <= 8192 && data[key].set(obj);
}

// Reject unknown fields before parseProfile can silently discard them on a later save.
inline bool load(ProfileManager &manager, const String &id, Capabilities caps, Profile &profile) {
    if (!userId({id.c_str(), id.length()}))
        return false;
    return manager.loadProfile(id, profile, [&](JsonObjectConst obj) { return obj["id"] == id && !validate(obj, caps); }) &&
           profile.id == id;
}

inline bool matches(const Profile &actual, JsonObjectConst expected) {
    JsonDocument doc(&psramAllocator);
    auto obj = doc.to<JsonObject>();
    writeProfile(obj, actual);
    return !doc.overflowed() && doc.as<JsonObjectConst>() == expected;
}
inline const char *manageProfile(Controller *controller, JsonObjectConst args, JsonObject data, bool deleting) {
    auto manager = controller->getProfileManager();
    Profile profile{};
    if (!manager || !userId(text(args["id"])) || !load(*manager, args["id"].as<String>(), {true, true, true}, profile) ||
        args["id"] != profile.id)
        return "User profile unavailable";
    const auto &id = profile.id;
    const auto &settings = controller->getSettings();
    if (controller->isActive() || controller->isUpdating())
        return "Machine busy";
    if (deleting) {
        if (args["confirmId"] != id || !manager->deleteProfile(id, true) || manager->profileExists(id) ||
            manager->hasProfileImage(id))
            return "Cannot delete active, startup or unavailable profile; check device state";
        data["deleted"] = true;
    } else {
        const bool favorite = args["favorite"].as<bool>();
        if (favorite && !manager->addFavoritedProfile(id))
            return "Favorite limit reached";
        if (!favorite && profile.favorite)
            manager->removeFavoritedProfile(id);
        const auto &ids = settings.getFavoritedProfiles();
        if ((std::find(ids.begin(), ids.end(), id) != ids.end()) != favorite)
            return "Favorite verification failed";
        data["favorite"] = favorite;
        data["saved"] = true;
    }
    data["id"] = id;
    return nullptr;
}
} // namespace mcp::profile_detail

namespace mcp {
inline const char *profiles(Controller *controller, const char *name, JsonObjectConst args, JsonObject data) {
    using namespace profile_detail;
    if (!strcmp(name, "delete_profile") || !strcmp(name, "set_profile_favorite"))
        return manageProfile(controller, args, data, !strcmp(name, "delete_profile"));
    const bool check = !strcmp(name, "validate_profile");
    const bool create = !strcmp(name, "create_profile");
    const bool update = !strcmp(name, "update_profile");
    const bool select = !strcmp(name, "select_profile");
    if (!(check || create || update || select) || args.size() != (update ? 2U : 1U))
        return "Invalid profile operation or arguments";
    if (controller->isActive() || controller->isUpdating())
        return "Machine busy";
    auto manager = controller->getProfileManager();
    if (!manager)
        return "Profile storage unavailable";
    const auto hw = controller->getSystemInfo().capabilities;
    const Capabilities caps{hw.pressure, hw.dimming, controller->isVolumetricAvailable()};
    const auto validation = validationCaps(caps, check);
    constexpr Capabilities inspectOnly{true, true, true};
    constexpr const char *unavailable = "Profile unavailable, unsafe or unsupported";
    constexpr const char *memory = "Insufficient memory for profile";
    Profile current{};
    if (update || select) {
        if (!userId(text(args["id"])) || !load(*manager, args["id"].as<String>(), inspectOnly, current) ||
            current.id != args["id"].as<const char *>())
            return unavailable;
    }

    Profile proposed{};
    if (select) {
        proposed = std::move(current);
        proposed.selected = true;
    } else {
        auto input = args["profile"].as<JsonObjectConst>();
        if (auto error = validate(input, validation))
            return error;
        if (!check && ((!input["id"].isUnbound() && (create || input["id"] != current.id)) ||
                       (!input["selected"].isUnbound() && input["selected"] != current.selected) ||
                       (!input["favorite"].isUnbound() && input["favorite"] != current.favorite)))
            return "ID, selected and favorite are device-managed";
        JsonDocument copy(&psramAllocator);
        if (!copy.set(input) || copy.overflowed() || !parseProfile(copy.as<JsonObject>(), proposed))
            return memory;
        if (update) {
            proposed.id = current.id;
            if (proposed.id != current.id)
                return memory;
            proposed.selected = current.selected;
            proposed.favorite = current.favorite;
        }
    }
    JsonDocument scratch(&psramAllocator);
    auto state = check ? data : scratch.to<JsonObject>();
    if (!snapshot(state, "proposed", proposed))
        return memory;
    auto normalized = state["proposed"].as<JsonObject>();
    if (proposed.id.isEmpty())
        normalized.remove("id");
    if (auto error = validate(normalized, validation))
        return error;
    if (check) {
        data["valid"] = true;
        if (!caps.volumetric && validate(normalized, caps))
            data["warning"] = "Weight control unavailable; connect a scale before saving or selecting this profile";
        return nullptr;
    }

    const String active = controller->getSettings().getSelectedProfile();
    if (active != manager->snapshotSelectedProfile().id)
        return "Active profile changed";
    // saveProfile reloads the active file; retain its expected contents for verification.
    if (!select && active != proposed.id && !active.isEmpty()) {
        Profile saved{};
        // The firmware's default profile includes a weight stop even when the scale is offline.
        // Utility profiles have their own phase rules. Only inspect the exact built-in IDs, never import them.
        const bool loaded = ProfileManager::isSystemProfile(active)
                                ? manager->loadProfile(active, saved)
                                : load(*manager, active, {hw.pressure, hw.dimming, true}, saved);
        if (!loaded || saved.id != active)
            return unavailable;
        if (!snapshot(state, "savedActive", saved))
            return memory;
    }
    if (create) {
        // Preassign to avoid overwrites and the manager's implicit auto-favorite.
        proposed.id = generateShortID();
        if (proposed.id.length() != 10 || manager->profileExists(proposed.id) || proposed.id == active)
            return "Could not allocate a new profile ID";
        if (!normalized["id"].set(proposed.id))
            return memory;
    }
    if (controller->isActive() || controller->isUpdating() || controller->getSettings().getSelectedProfile() != active)
        return "Machine busy or active profile changed";
    if (select ? !manager->selectProfile(proposed.id) : !manager->saveProfile(proposed))
        return "Profile operation failed; check device state";
    Profile verified{};
    const auto live = manager->snapshotSelectedProfile();
    const String &expectedActive = select ? proposed.id : active;
    if (!load(*manager, proposed.id, caps, verified) || !matches(verified, normalized) ||
        controller->getSettings().getSelectedProfile() != expectedActive || live.id != expectedActive ||
        (!expectedActive.isEmpty() && !matches(live, expectedActive == proposed.id ? JsonObjectConst(normalized)
                                                                                   : state["savedActive"].as<JsonObjectConst>())))
        return "Profile verification failed; check device state before retrying";
    data["id"] = proposed.id;
    data["saved"] = true;
    return nullptr;
}
} // namespace mcp
