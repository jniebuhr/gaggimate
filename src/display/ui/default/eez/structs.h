#ifndef EEZ_LVGL_UI_STRUCTS_H
#define EEZ_LVGL_UI_STRUCTS_H

#include "eez-flow.h"

#include <stdbool.h>
#include <stdint.h>

#include "vars.h"

using eez::ArrayOf;
using eez::BooleanValue;
using eez::FloatValue;
using eez::IntegerValue;
using eez::StringValue;
using eez::Value;

enum FlowStructures {
    FLOW_STRUCTURE_SYSTEM_STATUS = 16384,
    FLOW_STRUCTURE_PROFILE_INFO = 16385,
    FLOW_STRUCTURE_BOILER = 16386,
    FLOW_STRUCTURE_UI_FLAGS = 16387,
    FLOW_STRUCTURE_BREW_PROCESS = 16388,
    FLOW_STRUCTURE_WARNINGS = 16389,
    FLOW_STRUCTURE_PROFILE_TILE = 16390
};

enum FlowArrayOfStructures {
    FLOW_ARRAY_OF_STRUCTURE_SYSTEM_STATUS = 81920,
    FLOW_ARRAY_OF_STRUCTURE_PROFILE_INFO = 81921,
    FLOW_ARRAY_OF_STRUCTURE_BOILER = 81922,
    FLOW_ARRAY_OF_STRUCTURE_UI_FLAGS = 81923,
    FLOW_ARRAY_OF_STRUCTURE_BREW_PROCESS = 81924,
    FLOW_ARRAY_OF_STRUCTURE_WARNINGS = 81925,
    FLOW_ARRAY_OF_STRUCTURE_PROFILE_TILE = 81926
};

enum SystemStatusFlowStructureFields {
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_BLUETOOTH = 0,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_UPDATE_AVAILABLE = 1,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_WIFI = 2,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_ERROR = 3,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_ERROR_LABEL = 4,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_TIME = 5,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_VOLUMETRIC_AVAILABLE = 6,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_CONTROLLER_VERSION = 7,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_DISPLAY_VERSION = 8,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_IN_MENU = 9,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_PRESSURE_AVAILABLE = 10,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_BLUETOOTH_SCALES = 11,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_GRIND_AVAILABLE = 12,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_MODE = 13,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_QRCODE_CONTENT = 14,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_NETWORK = 15,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_IP = 16,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_AP_ACTIVE = 17,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_DUAL_BOILER = 18,
    FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_WAITING_CONTROLLER = 19,
    FLOW_STRUCTURE_SYSTEM_STATUS_NUM_FIELDS
};

enum ProfileInfoFlowStructureFields {
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_NAME = 0,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_TEMPERATURE = 1,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_TIME = 2,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_PHASES = 3,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_STEPS = 4,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_IS_VOLUMETRIC = 5,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_IS_CURRENT = 6,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_TARGET_WEIGHT = 7,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_DIRTY = 8,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_IS_PRO = 9,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_HAS_IMAGE = 10,
    FLOW_STRUCTURE_PROFILE_INFO_FIELD_IMAGE_LOADED = 11,
    FLOW_STRUCTURE_PROFILE_INFO_NUM_FIELDS
};

enum BoilerFlowStructureFields {
    FLOW_STRUCTURE_BOILER_FIELD_CURRENT_PRESSURE = 0,
    FLOW_STRUCTURE_BOILER_FIELD_TARGET_PRESSURE = 1,
    FLOW_STRUCTURE_BOILER_FIELD_CURRENT_TEMPERATURE = 2,
    FLOW_STRUCTURE_BOILER_FIELD_TARGET_TEMPERATURE = 3,
    FLOW_STRUCTURE_BOILER_FIELD_MAX_PRESSURE = 4,
    FLOW_STRUCTURE_BOILER_FIELD_MAX_TEMPERATURE = 5,
    FLOW_STRUCTURE_BOILER_NUM_FIELDS
};

enum UIFlagsFlowStructureFields {
    FLOW_STRUCTURE_UI_FLAGS_FIELD_BREW_ADJUSTMENTS = 0,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_GRIND_ACTIVE = 1,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_ACTIVE = 2,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_GRIND_VOLUMETRIC = 3,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_HEATING_FLASH = 4,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_TEMPERATURE_STABLE = 5,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_HAS_PREV_PROFILE = 6,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_HAS_NEXT_PROFILE = 7,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_BREW_CONFIRM_VISIBLE = 8,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_CHART_MODE = 9,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_DETAILS_VISIBLE = 10,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_STEAM_ACTIVE = 11,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_GRID = 12,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_SINGLE = 13,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_LAYOUT_MENU = 14,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_PAGE = 15,
    FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_PAGE_COUNT = 16,
    FLOW_STRUCTURE_UI_FLAGS_NUM_FIELDS
};

enum BrewProcessFlowStructureFields {
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_BOILER_TARGET_TEMPERATURE = 0,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_TEMPERATURE = 1,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_TIME = 2,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_PHASES = 3,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_STEPS = 4,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_IS_VOLUMETRIC = 5,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_IS_CURRENT = 6,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_TARGET_WEIGHT = 7,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_TYPE = 8,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_NAME = 9,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_VALUE_CURRENT = 10,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_VALUE_TARGET = 11,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_VALUE_IS_WEIGHT = 12,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_ELAPSED_TIME = 13,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_ELAPSED_PERCENTAGE = 14,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_IS_COMPLETE = 15,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_CURRENT_VOLUME = 16,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_CURRENT_FLOW = 17,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_SHOT_MAX_PRESSURE = 18,
    FLOW_STRUCTURE_BREW_PROCESS_FIELD_SHOT_AVG_FLOW = 19,
    FLOW_STRUCTURE_BREW_PROCESS_NUM_FIELDS
};

enum WarningsFlowStructureFields {
    FLOW_STRUCTURE_WARNINGS_FIELD_WATER_WARN = 0,
    FLOW_STRUCTURE_WARNINGS_FIELD_WATER_ERROR = 1,
    FLOW_STRUCTURE_WARNINGS_FIELD_FLUSH_WARN = 2,
    FLOW_STRUCTURE_WARNINGS_FIELD_FLUSH_ERROR = 3,
    FLOW_STRUCTURE_WARNINGS_FIELD_SWITCH_WARN = 4,
    FLOW_STRUCTURE_WARNINGS_FIELD_SWITCH_ERROR = 5,
    FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_CONNECTED_WARN = 6,
    FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_CONNECTED_ERROR = 7,
    FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_BATTERY_WARN = 8,
    FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_BATTERY_ERROR = 9,
    FLOW_STRUCTURE_WARNINGS_FIELD_TEMPERATURE_WARN = 10,
    FLOW_STRUCTURE_WARNINGS_FIELD_TEMPERATURE_ERROR = 11,
    FLOW_STRUCTURE_WARNINGS_FIELD_CLEAN_ERROR = 12,
    FLOW_STRUCTURE_WARNINGS_FIELD_CLEAN_WARN = 13,
    FLOW_STRUCTURE_WARNINGS_FIELD_LABELS = 14,
    FLOW_STRUCTURE_WARNINGS_NUM_FIELDS
};

enum ProfileTileFlowStructureFields {
    FLOW_STRUCTURE_PROFILE_TILE_FIELD_FILLED = 0,
    FLOW_STRUCTURE_PROFILE_TILE_FIELD_NAME = 1,
    FLOW_STRUCTURE_PROFILE_TILE_FIELD_IS_CURRENT = 2,
    FLOW_STRUCTURE_PROFILE_TILE_FIELD_IMAGE_LOADED = 3,
    FLOW_STRUCTURE_PROFILE_TILE_NUM_FIELDS
};

struct SystemStatusValue {
    Value value;

    SystemStatusValue() { value = Value::makeArrayRef(FLOW_STRUCTURE_SYSTEM_STATUS_NUM_FIELDS, FLOW_STRUCTURE_SYSTEM_STATUS, 0); }

    SystemStatusValue(Value value) : value(value) {}

    operator Value() const { return value; }

    operator bool() const { return value.isArray(); }

    bool bluetooth() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_BLUETOOTH].getBoolean(); }
    void bluetooth(bool bluetooth) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_BLUETOOTH] = BooleanValue(bluetooth);
    }

    bool update_available() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_UPDATE_AVAILABLE].getBoolean(); }
    void update_available(bool update_available) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_UPDATE_AVAILABLE] = BooleanValue(update_available);
    }

    bool wifi() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_WIFI].getBoolean(); }
    void wifi(bool wifi) { value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_WIFI] = BooleanValue(wifi); }

    bool error() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_ERROR].getBoolean(); }
    void error(bool error) { value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_ERROR] = BooleanValue(error); }

    const char *error_label() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_ERROR_LABEL].getString(); }
    void error_label(const char *error_label) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_ERROR_LABEL] = StringValue(error_label);
    }

    const char *time() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_TIME].getString(); }
    void time(const char *time) { value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_TIME] = StringValue(time); }

    bool volumetric_available() {
        return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_VOLUMETRIC_AVAILABLE].getBoolean();
    }
    void volumetric_available(bool volumetric_available) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_VOLUMETRIC_AVAILABLE] = BooleanValue(volumetric_available);
    }

    const char *controller_version() {
        return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_CONTROLLER_VERSION].getString();
    }
    void controller_version(const char *controller_version) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_CONTROLLER_VERSION] = StringValue(controller_version);
    }

    const char *display_version() {
        return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_DISPLAY_VERSION].getString();
    }
    void display_version(const char *display_version) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_DISPLAY_VERSION] = StringValue(display_version);
    }

    bool in_menu() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_IN_MENU].getBoolean(); }
    void in_menu(bool in_menu) { value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_IN_MENU] = BooleanValue(in_menu); }

    bool pressure_available() {
        return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_PRESSURE_AVAILABLE].getBoolean();
    }
    void pressure_available(bool pressure_available) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_PRESSURE_AVAILABLE] = BooleanValue(pressure_available);
    }

    bool bluetooth_scales() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_BLUETOOTH_SCALES].getBoolean(); }
    void bluetooth_scales(bool bluetooth_scales) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_BLUETOOTH_SCALES] = BooleanValue(bluetooth_scales);
    }

    bool grind_available() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_GRIND_AVAILABLE].getBoolean(); }
    void grind_available(bool grind_available) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_GRIND_AVAILABLE] = BooleanValue(grind_available);
    }

    int mode() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_MODE].getInt(); }
    void mode(int mode) { value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_MODE] = IntegerValue(mode); }

    const char *qrcodeContent() {
        return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_QRCODE_CONTENT].getString();
    }
    void qrcodeContent(const char *qrcodeContent) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_QRCODE_CONTENT] = StringValue(qrcodeContent);
    }

    const char *network() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_NETWORK].getString(); }
    void network(const char *network) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_NETWORK] = StringValue(network);
    }

    const char *ip() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_IP].getString(); }
    void ip(const char *ip) { value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_IP] = StringValue(ip); }

    bool ap_active() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_AP_ACTIVE].getBoolean(); }
    void ap_active(bool ap_active) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_AP_ACTIVE] = BooleanValue(ap_active);
    }

    bool dual_boiler() { return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_DUAL_BOILER].getBoolean(); }
    void dual_boiler(bool dual_boiler) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_DUAL_BOILER] = BooleanValue(dual_boiler);
    }

    bool waiting_controller() {
        return value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_WAITING_CONTROLLER].getBoolean();
    }
    void waiting_controller(bool waiting_controller) {
        value.getArray()->values[FLOW_STRUCTURE_SYSTEM_STATUS_FIELD_WAITING_CONTROLLER] = BooleanValue(waiting_controller);
    }
};

typedef ArrayOf<SystemStatusValue, FLOW_ARRAY_OF_STRUCTURE_SYSTEM_STATUS> ArrayOfSystemStatusValue;
struct ProfileInfoValue {
    Value value;

    ProfileInfoValue() { value = Value::makeArrayRef(FLOW_STRUCTURE_PROFILE_INFO_NUM_FIELDS, FLOW_STRUCTURE_PROFILE_INFO, 0); }

    ProfileInfoValue(Value value) : value(value) {}

    operator Value() const { return value; }

    operator bool() const { return value.isArray(); }

    const char *name() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_NAME].getString(); }
    void name(const char *name) { value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_NAME] = StringValue(name); }

    float temperature() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_TEMPERATURE].getFloat(); }
    void temperature(float temperature) {
        value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_TEMPERATURE] = FloatValue(temperature);
    }

    const char *time() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_TIME].getString(); }
    void time(const char *time) { value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_TIME] = StringValue(time); }

    int phases() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_PHASES].getInt(); }
    void phases(int phases) { value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_PHASES] = IntegerValue(phases); }

    int steps() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_STEPS].getInt(); }
    void steps(int steps) { value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_STEPS] = IntegerValue(steps); }

    bool is_volumetric() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_IS_VOLUMETRIC].getBoolean(); }
    void is_volumetric(bool is_volumetric) {
        value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_IS_VOLUMETRIC] = BooleanValue(is_volumetric);
    }

    bool is_current() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_IS_CURRENT].getBoolean(); }
    void is_current(bool is_current) {
        value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_IS_CURRENT] = BooleanValue(is_current);
    }

    float target_weight() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_TARGET_WEIGHT].getFloat(); }
    void target_weight(float target_weight) {
        value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_TARGET_WEIGHT] = FloatValue(target_weight);
    }

    bool dirty() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_DIRTY].getBoolean(); }
    void dirty(bool dirty) { value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_DIRTY] = BooleanValue(dirty); }

    bool is_pro() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_IS_PRO].getBoolean(); }
    void is_pro(bool is_pro) { value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_IS_PRO] = BooleanValue(is_pro); }

    bool has_image() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_HAS_IMAGE].getBoolean(); }
    void has_image(bool has_image) {
        value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_HAS_IMAGE] = BooleanValue(has_image);
    }

    bool image_loaded() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_IMAGE_LOADED].getBoolean(); }
    void image_loaded(bool image_loaded) {
        value.getArray()->values[FLOW_STRUCTURE_PROFILE_INFO_FIELD_IMAGE_LOADED] = BooleanValue(image_loaded);
    }
};

typedef ArrayOf<ProfileInfoValue, FLOW_ARRAY_OF_STRUCTURE_PROFILE_INFO> ArrayOfProfileInfoValue;
struct BoilerValue {
    Value value;

    BoilerValue() { value = Value::makeArrayRef(FLOW_STRUCTURE_BOILER_NUM_FIELDS, FLOW_STRUCTURE_BOILER, 0); }

    BoilerValue(Value value) : value(value) {}

    operator Value() const { return value; }

    operator bool() const { return value.isArray(); }

    float current_pressure() { return value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_CURRENT_PRESSURE].getFloat(); }
    void current_pressure(float current_pressure) {
        value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_CURRENT_PRESSURE] = FloatValue(current_pressure);
    }

    float target_pressure() { return value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_TARGET_PRESSURE].getFloat(); }
    void target_pressure(float target_pressure) {
        value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_TARGET_PRESSURE] = FloatValue(target_pressure);
    }

    float current_temperature() { return value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_CURRENT_TEMPERATURE].getFloat(); }
    void current_temperature(float current_temperature) {
        value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_CURRENT_TEMPERATURE] = FloatValue(current_temperature);
    }

    float target_temperature() { return value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_TARGET_TEMPERATURE].getFloat(); }
    void target_temperature(float target_temperature) {
        value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_TARGET_TEMPERATURE] = FloatValue(target_temperature);
    }

    float max_pressure() { return value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_MAX_PRESSURE].getFloat(); }
    void max_pressure(float max_pressure) {
        value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_MAX_PRESSURE] = FloatValue(max_pressure);
    }

    float max_temperature() { return value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_MAX_TEMPERATURE].getFloat(); }
    void max_temperature(float max_temperature) {
        value.getArray()->values[FLOW_STRUCTURE_BOILER_FIELD_MAX_TEMPERATURE] = FloatValue(max_temperature);
    }
};

typedef ArrayOf<BoilerValue, FLOW_ARRAY_OF_STRUCTURE_BOILER> ArrayOfBoilerValue;
struct UIFlagsValue {
    Value value;

    UIFlagsValue() { value = Value::makeArrayRef(FLOW_STRUCTURE_UI_FLAGS_NUM_FIELDS, FLOW_STRUCTURE_UI_FLAGS, 0); }

    UIFlagsValue(Value value) : value(value) {}

    operator Value() const { return value; }

    operator bool() const { return value.isArray(); }

    bool brew_adjustments() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_BREW_ADJUSTMENTS].getBoolean(); }
    void brew_adjustments(bool brew_adjustments) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_BREW_ADJUSTMENTS] = BooleanValue(brew_adjustments);
    }

    bool grind_active() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_GRIND_ACTIVE].getBoolean(); }
    void grind_active(bool grind_active) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_GRIND_ACTIVE] = BooleanValue(grind_active);
    }

    bool active() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_ACTIVE].getBoolean(); }
    void active(bool active) { value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_ACTIVE] = BooleanValue(active); }

    bool grind_volumetric() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_GRIND_VOLUMETRIC].getBoolean(); }
    void grind_volumetric(bool grind_volumetric) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_GRIND_VOLUMETRIC] = BooleanValue(grind_volumetric);
    }

    bool heating_flash() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_HEATING_FLASH].getBoolean(); }
    void heating_flash(bool heating_flash) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_HEATING_FLASH] = BooleanValue(heating_flash);
    }

    bool temperature_stable() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_TEMPERATURE_STABLE].getBoolean(); }
    void temperature_stable(bool temperature_stable) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_TEMPERATURE_STABLE] = BooleanValue(temperature_stable);
    }

    bool has_prev_profile() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_HAS_PREV_PROFILE].getBoolean(); }
    void has_prev_profile(bool has_prev_profile) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_HAS_PREV_PROFILE] = BooleanValue(has_prev_profile);
    }

    bool has_next_profile() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_HAS_NEXT_PROFILE].getBoolean(); }
    void has_next_profile(bool has_next_profile) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_HAS_NEXT_PROFILE] = BooleanValue(has_next_profile);
    }

    bool brew_confirm_visible() {
        return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_BREW_CONFIRM_VISIBLE].getBoolean();
    }
    void brew_confirm_visible(bool brew_confirm_visible) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_BREW_CONFIRM_VISIBLE] = BooleanValue(brew_confirm_visible);
    }

    bool chart_mode() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_CHART_MODE].getBoolean(); }
    void chart_mode(bool chart_mode) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_CHART_MODE] = BooleanValue(chart_mode);
    }

    bool profile_details_visible() {
        return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_DETAILS_VISIBLE].getBoolean();
    }
    void profile_details_visible(bool profile_details_visible) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_DETAILS_VISIBLE] = BooleanValue(profile_details_visible);
    }

    bool steam_active() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_STEAM_ACTIVE].getBoolean(); }
    void steam_active(bool steam_active) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_STEAM_ACTIVE] = BooleanValue(steam_active);
    }

    bool profile_grid() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_GRID].getBoolean(); }
    void profile_grid(bool profile_grid) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_GRID] = BooleanValue(profile_grid);
    }

    bool profile_single() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_SINGLE].getBoolean(); }
    void profile_single(bool profile_single) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_SINGLE] = BooleanValue(profile_single);
    }

    bool profile_layout_menu() {
        return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_LAYOUT_MENU].getBoolean();
    }
    void profile_layout_menu(bool profile_layout_menu) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_LAYOUT_MENU] = BooleanValue(profile_layout_menu);
    }

    int profile_page() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_PAGE].getInt(); }
    void profile_page(int profile_page) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_PAGE] = IntegerValue(profile_page);
    }

    int profile_page_count() { return value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_PAGE_COUNT].getInt(); }
    void profile_page_count(int profile_page_count) {
        value.getArray()->values[FLOW_STRUCTURE_UI_FLAGS_FIELD_PROFILE_PAGE_COUNT] = IntegerValue(profile_page_count);
    }
};

typedef ArrayOf<UIFlagsValue, FLOW_ARRAY_OF_STRUCTURE_UI_FLAGS> ArrayOfUIFlagsValue;
struct BrewProcessValue {
    Value value;

    BrewProcessValue() { value = Value::makeArrayRef(FLOW_STRUCTURE_BREW_PROCESS_NUM_FIELDS, FLOW_STRUCTURE_BREW_PROCESS, 0); }

    BrewProcessValue(Value value) : value(value) {}

    operator Value() const { return value; }

    operator bool() const { return value.isArray(); }

    float boiler_target_temperature() {
        return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_BOILER_TARGET_TEMPERATURE].getFloat();
    }
    void boiler_target_temperature(float boiler_target_temperature) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_BOILER_TARGET_TEMPERATURE] =
            FloatValue(boiler_target_temperature);
    }

    float profile_temperature() {
        return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_TEMPERATURE].getFloat();
    }
    void profile_temperature(float profile_temperature) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_TEMPERATURE] = FloatValue(profile_temperature);
    }

    const char *profile_time() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_TIME].getString(); }
    void profile_time(const char *profile_time) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_TIME] = StringValue(profile_time);
    }

    int profile_phases() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_PHASES].getInt(); }
    void profile_phases(int profile_phases) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_PHASES] = IntegerValue(profile_phases);
    }

    int profile_steps() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_STEPS].getInt(); }
    void profile_steps(int profile_steps) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_STEPS] = IntegerValue(profile_steps);
    }

    bool profile_is_volumetric() {
        return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_IS_VOLUMETRIC].getBoolean();
    }
    void profile_is_volumetric(bool profile_is_volumetric) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_IS_VOLUMETRIC] = BooleanValue(profile_is_volumetric);
    }

    bool profile_is_current() {
        return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_IS_CURRENT].getBoolean();
    }
    void profile_is_current(bool profile_is_current) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_IS_CURRENT] = BooleanValue(profile_is_current);
    }

    float profile_target_weight() {
        return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_TARGET_WEIGHT].getFloat();
    }
    void profile_target_weight(float profile_target_weight) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PROFILE_TARGET_WEIGHT] = FloatValue(profile_target_weight);
    }

    const char *phase_type() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_TYPE].getString(); }
    void phase_type(const char *phase_type) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_TYPE] = StringValue(phase_type);
    }

    const char *phase_name() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_NAME].getString(); }
    void phase_name(const char *phase_name) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_NAME] = StringValue(phase_name);
    }

    float phase_value_current() {
        return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_VALUE_CURRENT].getFloat();
    }
    void phase_value_current(float phase_value_current) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_VALUE_CURRENT] = FloatValue(phase_value_current);
    }

    float phase_value_target() {
        return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_VALUE_TARGET].getFloat();
    }
    void phase_value_target(float phase_value_target) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_VALUE_TARGET] = FloatValue(phase_value_target);
    }

    bool phase_value_is_weight() {
        return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_VALUE_IS_WEIGHT].getBoolean();
    }
    void phase_value_is_weight(bool phase_value_is_weight) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_PHASE_VALUE_IS_WEIGHT] = BooleanValue(phase_value_is_weight);
    }

    const char *elapsed_time() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_ELAPSED_TIME].getString(); }
    void elapsed_time(const char *elapsed_time) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_ELAPSED_TIME] = StringValue(elapsed_time);
    }

    float elapsed_percentage() {
        return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_ELAPSED_PERCENTAGE].getFloat();
    }
    void elapsed_percentage(float elapsed_percentage) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_ELAPSED_PERCENTAGE] = FloatValue(elapsed_percentage);
    }

    bool is_complete() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_IS_COMPLETE].getBoolean(); }
    void is_complete(bool is_complete) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_IS_COMPLETE] = BooleanValue(is_complete);
    }

    float current_volume() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_CURRENT_VOLUME].getFloat(); }
    void current_volume(float current_volume) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_CURRENT_VOLUME] = FloatValue(current_volume);
    }

    float current_flow() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_CURRENT_FLOW].getFloat(); }
    void current_flow(float current_flow) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_CURRENT_FLOW] = FloatValue(current_flow);
    }

    float shot_max_pressure() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_SHOT_MAX_PRESSURE].getFloat(); }
    void shot_max_pressure(float shot_max_pressure) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_SHOT_MAX_PRESSURE] = FloatValue(shot_max_pressure);
    }

    float shot_avg_flow() { return value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_SHOT_AVG_FLOW].getFloat(); }
    void shot_avg_flow(float shot_avg_flow) {
        value.getArray()->values[FLOW_STRUCTURE_BREW_PROCESS_FIELD_SHOT_AVG_FLOW] = FloatValue(shot_avg_flow);
    }
};

typedef ArrayOf<BrewProcessValue, FLOW_ARRAY_OF_STRUCTURE_BREW_PROCESS> ArrayOfBrewProcessValue;
struct WarningsValue {
    Value value;

    WarningsValue() { value = Value::makeArrayRef(FLOW_STRUCTURE_WARNINGS_NUM_FIELDS, FLOW_STRUCTURE_WARNINGS, 0); }

    WarningsValue(Value value) : value(value) {}

    operator Value() const { return value; }

    operator bool() const { return value.isArray(); }

    bool waterWarn() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_WATER_WARN].getBoolean(); }
    void waterWarn(bool waterWarn) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_WATER_WARN] = BooleanValue(waterWarn);
    }

    bool waterError() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_WATER_ERROR].getBoolean(); }
    void waterError(bool waterError) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_WATER_ERROR] = BooleanValue(waterError);
    }

    bool flushWarn() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_FLUSH_WARN].getBoolean(); }
    void flushWarn(bool flushWarn) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_FLUSH_WARN] = BooleanValue(flushWarn);
    }

    bool flushError() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_FLUSH_ERROR].getBoolean(); }
    void flushError(bool flushError) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_FLUSH_ERROR] = BooleanValue(flushError);
    }

    bool switchWarn() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SWITCH_WARN].getBoolean(); }
    void switchWarn(bool switchWarn) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SWITCH_WARN] = BooleanValue(switchWarn);
    }

    bool switchError() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SWITCH_ERROR].getBoolean(); }
    void switchError(bool switchError) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SWITCH_ERROR] = BooleanValue(switchError);
    }

    bool scaleConnectedWarn() {
        return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_CONNECTED_WARN].getBoolean();
    }
    void scaleConnectedWarn(bool scaleConnectedWarn) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_CONNECTED_WARN] = BooleanValue(scaleConnectedWarn);
    }

    bool scaleConnectedError() {
        return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_CONNECTED_ERROR].getBoolean();
    }
    void scaleConnectedError(bool scaleConnectedError) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_CONNECTED_ERROR] = BooleanValue(scaleConnectedError);
    }

    bool scaleBatteryWarn() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_BATTERY_WARN].getBoolean(); }
    void scaleBatteryWarn(bool scaleBatteryWarn) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_BATTERY_WARN] = BooleanValue(scaleBatteryWarn);
    }

    bool scaleBatteryError() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_BATTERY_ERROR].getBoolean(); }
    void scaleBatteryError(bool scaleBatteryError) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_SCALE_BATTERY_ERROR] = BooleanValue(scaleBatteryError);
    }

    bool temperatureWarn() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_TEMPERATURE_WARN].getBoolean(); }
    void temperatureWarn(bool temperatureWarn) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_TEMPERATURE_WARN] = BooleanValue(temperatureWarn);
    }

    bool temperatureError() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_TEMPERATURE_ERROR].getBoolean(); }
    void temperatureError(bool temperatureError) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_TEMPERATURE_ERROR] = BooleanValue(temperatureError);
    }

    bool cleanError() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_CLEAN_ERROR].getBoolean(); }
    void cleanError(bool cleanError) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_CLEAN_ERROR] = BooleanValue(cleanError);
    }

    bool cleanWarn() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_CLEAN_WARN].getBoolean(); }
    void cleanWarn(bool cleanWarn) {
        value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_CLEAN_WARN] = BooleanValue(cleanWarn);
    }

    const char *labels() { return value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_LABELS].getString(); }
    void labels(const char *labels) { value.getArray()->values[FLOW_STRUCTURE_WARNINGS_FIELD_LABELS] = StringValue(labels); }
};

typedef ArrayOf<WarningsValue, FLOW_ARRAY_OF_STRUCTURE_WARNINGS> ArrayOfWarningsValue;
struct ProfileTileValue {
    Value value;

    ProfileTileValue() { value = Value::makeArrayRef(FLOW_STRUCTURE_PROFILE_TILE_NUM_FIELDS, FLOW_STRUCTURE_PROFILE_TILE, 0); }

    ProfileTileValue(Value value) : value(value) {}

    operator Value() const { return value; }

    operator bool() const { return value.isArray(); }

    bool filled() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_TILE_FIELD_FILLED].getBoolean(); }
    void filled(bool filled) { value.getArray()->values[FLOW_STRUCTURE_PROFILE_TILE_FIELD_FILLED] = BooleanValue(filled); }

    const char *name() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_TILE_FIELD_NAME].getString(); }
    void name(const char *name) { value.getArray()->values[FLOW_STRUCTURE_PROFILE_TILE_FIELD_NAME] = StringValue(name); }

    bool is_current() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_TILE_FIELD_IS_CURRENT].getBoolean(); }
    void is_current(bool is_current) {
        value.getArray()->values[FLOW_STRUCTURE_PROFILE_TILE_FIELD_IS_CURRENT] = BooleanValue(is_current);
    }

    bool image_loaded() { return value.getArray()->values[FLOW_STRUCTURE_PROFILE_TILE_FIELD_IMAGE_LOADED].getBoolean(); }
    void image_loaded(bool image_loaded) {
        value.getArray()->values[FLOW_STRUCTURE_PROFILE_TILE_FIELD_IMAGE_LOADED] = BooleanValue(image_loaded);
    }
};

typedef ArrayOf<ProfileTileValue, FLOW_ARRAY_OF_STRUCTURE_PROFILE_TILE> ArrayOfProfileTileValue;

#endif /*EEZ_LVGL_UI_STRUCTS_H*/