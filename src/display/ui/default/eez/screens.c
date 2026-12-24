#include <string.h>

#include "actions.h"
#include "fonts.h"
#include "images.h"
#include "screens.h"
#include "styles.h"
#include "ui.h"
#include "vars.h"

#include <string.h>

objects_t objects;

static const char *screen_names[] = {"StandbyScreen", "BrewScreen",  "StatusScreen", "MenuScreenNew",    "SteamScreen",
                                     "WaterScreen",   "GrindScreen", "InfoScreen",   "NewProfileScreen", "WelcomeScreen"};
static const char *object_names[] = {"standby_screen",
                                     "brew_screen",
                                     "status_screen",
                                     "menu_screen_new",
                                     "steam_screen",
                                     "water_screen",
                                     "grind_screen",
                                     "info_screen",
                                     "new_profile_screen",
                                     "welcome_screen",
                                     "brew_dials",
                                     "brew_dials__temp_gauge",
                                     "brew_dials__temp_gauge_full",
                                     "brew_dials__pressure_gauge",
                                     "brew_dials__standby_icon",
                                     "brew_dials__menu_icon",
                                     "brew_dials__temp_icon",
                                     "brew_dials__pressure_icon",
                                     "brew_dials__pressure_text",
                                     "brew_dials__temp_text",
                                     "brew_dials__temp_text_full",
                                     "obj0",
                                     "obj0__steam_switch_on",
                                     "obj0__scale_lost",
                                     "obj0__scale_battery",
                                     "obj0__flush_reminder",
                                     "obj0__water_low",
                                     "obj0__temp_unstable",
                                     "obj0__clean_pending",
                                     "status_dials",
                                     "status_dials__temp_gauge",
                                     "status_dials__temp_gauge_full",
                                     "status_dials__pressure_gauge",
                                     "status_dials__standby_icon",
                                     "status_dials__menu_icon",
                                     "status_dials__temp_icon",
                                     "status_dials__pressure_icon",
                                     "status_dials__pressure_text",
                                     "status_dials__temp_text",
                                     "status_dials__temp_text_full",
                                     "new_menu_dials",
                                     "new_menu_dials__temp_gauge",
                                     "new_menu_dials__temp_gauge_full",
                                     "new_menu_dials__pressure_gauge",
                                     "new_menu_dials__standby_icon",
                                     "new_menu_dials__menu_icon",
                                     "new_menu_dials__temp_icon",
                                     "new_menu_dials__pressure_icon",
                                     "new_menu_dials__pressure_text",
                                     "new_menu_dials__temp_text",
                                     "new_menu_dials__temp_text_full",
                                     "obj1",
                                     "obj1__steam_switch_on",
                                     "obj1__scale_lost",
                                     "obj1__scale_battery",
                                     "obj1__flush_reminder",
                                     "obj1__water_low",
                                     "obj1__temp_unstable",
                                     "obj1__clean_pending",
                                     "steam_dials",
                                     "steam_dials__temp_gauge",
                                     "steam_dials__temp_gauge_full",
                                     "steam_dials__pressure_gauge",
                                     "steam_dials__standby_icon",
                                     "steam_dials__menu_icon",
                                     "steam_dials__temp_icon",
                                     "steam_dials__pressure_icon",
                                     "steam_dials__pressure_text",
                                     "steam_dials__temp_text",
                                     "steam_dials__temp_text_full",
                                     "water_dials",
                                     "water_dials__temp_gauge",
                                     "water_dials__temp_gauge_full",
                                     "water_dials__pressure_gauge",
                                     "water_dials__standby_icon",
                                     "water_dials__menu_icon",
                                     "water_dials__temp_icon",
                                     "water_dials__pressure_icon",
                                     "water_dials__pressure_text",
                                     "water_dials__temp_text",
                                     "water_dials__temp_text_full",
                                     "grind_dials",
                                     "grind_dials__temp_gauge",
                                     "grind_dials__temp_gauge_full",
                                     "grind_dials__pressure_gauge",
                                     "grind_dials__standby_icon",
                                     "grind_dials__menu_icon",
                                     "grind_dials__temp_icon",
                                     "grind_dials__pressure_icon",
                                     "grind_dials__pressure_text",
                                     "grind_dials__temp_text",
                                     "grind_dials__temp_text_full",
                                     "obj2",
                                     "obj2__temp_gauge",
                                     "obj2__temp_gauge_full",
                                     "obj2__pressure_gauge",
                                     "obj2__standby_icon",
                                     "obj2__menu_icon",
                                     "obj2__temp_icon",
                                     "obj2__pressure_icon",
                                     "obj2__pressure_text",
                                     "obj2__temp_text",
                                     "obj2__temp_text_full",
                                     "profile_dials_1",
                                     "profile_dials_1__temp_gauge",
                                     "profile_dials_1__temp_gauge_full",
                                     "profile_dials_1__pressure_gauge",
                                     "profile_dials_1__standby_icon",
                                     "profile_dials_1__menu_icon",
                                     "profile_dials_1__temp_icon",
                                     "profile_dials_1__pressure_icon",
                                     "profile_dials_1__pressure_text",
                                     "profile_dials_1__temp_text",
                                     "profile_dials_1__temp_text_full",
                                     "obj3",
                                     "touch_icon",
                                     "time",
                                     "standby_icons",
                                     "wifi_icon",
                                     "bluetooth_icon",
                                     "update_icon",
                                     "status",
                                     "forget_controller_button",
                                     "obj4",
                                     "obj5",
                                     "obj6",
                                     "start_button",
                                     "control_container",
                                     "mode_switch",
                                     "bluetooth_scale_icon",
                                     "flow_prediction_icon",
                                     "weight_label",
                                     "smart_dose_cup",
                                     "smart_dose_portafilter",
                                     "smart_dose_manual",
                                     "profile_info",
                                     "obj7",
                                     "profile_select_button",
                                     "profile_name",
                                     "settings_button",
                                     "adjustments",
                                     "temp_container",
                                     "target_temp",
                                     "down_temp_button",
                                     "up_temp_button",
                                     "obj8",
                                     "brew_target_time_container",
                                     "target_duration",
                                     "obj9",
                                     "up_duration_button",
                                     "down_duration_button",
                                     "brew_target_weight_container",
                                     "target_weight_1",
                                     "obj10",
                                     "up_weight_button",
                                     "down_weight_button",
                                     "remove_volumetric_button",
                                     "save_button",
                                     "accept_button",
                                     "save_as_new_button",
                                     "confirm_dialog",
                                     "obj11",
                                     "obj12",
                                     "confirm_back_button",
                                     "confirm_ignore_button",
                                     "obj13",
                                     "progress_view",
                                     "pause_button",
                                     "process_volume",
                                     "check_button",
                                     "current_duration",
                                     "target_duration_1",
                                     "target_weight_2",
                                     "target_temp_1",
                                     "image7",
                                     "image8",
                                     "image9",
                                     "step_label",
                                     "phase_label",
                                     "phase_progress",
                                     "bar_container",
                                     "brew_bar",
                                     "chart_view",
                                     "current_duration_1",
                                     "phase_label_1",
                                     "phase_progress_chart",
                                     "shot_chart",
                                     "process_volume_1",
                                     "chart_legend",
                                     "chart_legend_temp",
                                     "chart_legend_pressure",
                                     "chart_legend_flow",
                                     "chart_legend_weight",
                                     "pause_button_1",
                                     "check_button_1",
                                     "btn_brew_1",
                                     "btn_steam_1",
                                     "btn_water_1",
                                     "btn_grind_1",
                                     "btn_settings_1",
                                     "status_icons",
                                     "obj14",
                                     "obj15",
                                     "obj16",
                                     "info_btn",
                                     "standby_btn",
                                     "main_label5",
                                     "image5_1",
                                     "target_temp2",
                                     "steam_down_temp_button",
                                     "steam_up_temp_button",
                                     "steam_toggle",
                                     "main_label6",
                                     "water_down_temp_button",
                                     "target_temp3",
                                     "image10",
                                     "water_up_temp_button",
                                     "water_start_button",
                                     "main_label4",
                                     "grind_start_button",
                                     "mode_switch1",
                                     "obj17",
                                     "obj18",
                                     "target_weight",
                                     "target_duration3_1",
                                     "target_symbol_1",
                                     "grind_down_weight_button",
                                     "grind_up_weight_button",
                                     "target_time",
                                     "target_duration3",
                                     "target_symbol",
                                     "grind_down_duration_button",
                                     "grind_up_duration_button",
                                     "obj19",
                                     "standby_icons_1",
                                     "wifi_icon_1",
                                     "bluetooth_icon_1",
                                     "update_icon_1",
                                     "obj20",
                                     "obj21",
                                     "obj22",
                                     "obj23",
                                     "qrcode",
                                     "obj24",
                                     "info_menu_icon",
                                     "single_view",
                                     "obj25",
                                     "profile_details",
                                     "simple_preview",
                                     "obj26",
                                     "obj27",
                                     "obj28",
                                     "obj29",
                                     "obj30",
                                     "obj31",
                                     "obj32",
                                     "chart_preview",
                                     "profile_temp_time_1",
                                     "obj33",
                                     "obj34",
                                     "obj35",
                                     "obj36",
                                     "obj37",
                                     "profile_chart",
                                     "obj38",
                                     "obj39",
                                     "image_preview",
                                     "profile_preview",
                                     "obj40",
                                     "obj41",
                                     "list_view",
                                     "obj42",
                                     "obj43",
                                     "obj44",
                                     "obj45",
                                     "obj46",
                                     "obj47",
                                     "obj48",
                                     "obj49",
                                     "obj50",
                                     "obj51",
                                     "obj52",
                                     "obj53",
                                     "obj54",
                                     "obj55",
                                     "obj56",
                                     "obj57",
                                     "obj58",
                                     "obj59",
                                     "obj60",
                                     "obj61",
                                     "obj62",
                                     "obj63",
                                     "obj64",
                                     "obj65",
                                     "obj66",
                                     "grid_view",
                                     "profile_grid",
                                     "profile_tile0",
                                     "profile_tile_image0",
                                     "obj67",
                                     "obj68",
                                     "profile_tile1",
                                     "profile_tile_image1",
                                     "obj69",
                                     "obj70",
                                     "profile_tile2",
                                     "profile_tile_image2",
                                     "obj71",
                                     "obj72",
                                     "profile_tile3",
                                     "profile_tile_image3",
                                     "obj73",
                                     "obj74",
                                     "profile_page_dots",
                                     "obj75",
                                     "obj76",
                                     "obj77",
                                     "obj78",
                                     "obj79",
                                     "obj80",
                                     "obj81",
                                     "obj82",
                                     "obj83",
                                     "obj84",
                                     "obj85",
                                     "obj86",
                                     "obj87",
                                     "obj88",
                                     "obj89",
                                     "obj90",
                                     "profile_layout_menu_button",
                                     "select_profile_1",
                                     "close_profile_selector",
                                     "previous_profile_1",
                                     "next_profile_1",
                                     "profile_layout_menu",
                                     "profile_layout_menu_card",
                                     "profile_layout_menu_single",
                                     "obj91",
                                     "obj92",
                                     "profile_layout_menu_grid",
                                     "obj93",
                                     "obj94",
                                     "obj95",
                                     "obj96",
                                     "welcome_icon",
                                     "standby_icons_2",
                                     "wifi_icon_2",
                                     "bluetooth_icon_2",
                                     "update_icon_2",
                                     "status_1",
                                     "qrcode_welcome",
                                     "obj97"};

screen_brew_screen_state_t screen_brew_screen_state;
screen_status_screen_state_t screen_status_screen_state;
screen_menu_screen_new_state_t screen_menu_screen_new_state;
screen_steam_screen_state_t screen_steam_screen_state;
screen_water_screen_state_t screen_water_screen_state;
screen_grind_screen_state_t screen_grind_screen_state;
screen_info_screen_state_t screen_info_screen_state;
screen_new_profile_screen_state_t screen_new_profile_screen_state;

//
// Event handlers
//

lv_obj_t *tick_value_change_obj;

static void event_handler_cb_standby_screen_standby_screen(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_wakeup(e);
    }
}

static void event_handler_cb_standby_screen_forget_controller_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_forget_controller(e);
    }
}

static void event_handler_cb_brew_screen_brew_screen(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_SCREEN_LOADED) {
        e->user_data = (void *)0;
        action_on_screen_load(e);
    }
    if (event == LV_EVENT_GESTURE) {
        e->user_data = (void *)0;
        action_on_screen_swipe(e);
    }
}

static void event_handler_cb_brew_screen_start_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_SHORT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_start(e);
    }
    if (event == LV_EVENT_LONG_PRESSED) {
        e->user_data = (void *)0;
        action_on_flush(e);
    }
}

static void event_handler_cb_brew_screen_mode_switch(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_volumetric_click(e);
    }
    if (event == LV_EVENT_LONG_PRESSED) {
        e->user_data = (void *)0;
        action_on_volumetric_hold(e);
    }
}

static void event_handler_cb_brew_screen_smart_dose_cup(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_set_dose(e);
    }
}

static void event_handler_cb_brew_screen_smart_dose_portafilter(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_set_dose(e);
    }
}

static void event_handler_cb_brew_screen_smart_dose_manual(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_set_dose(e);
    }
}

static void event_handler_cb_brew_screen_profile_select_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_select(e);
    }
}

static void event_handler_cb_brew_screen_settings_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_settings(e);
    }
}

static void event_handler_cb_brew_screen_down_temp_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_temp_lower(e);
    }
}

static void event_handler_cb_brew_screen_up_temp_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_temp_raise(e);
    }
}

static void event_handler_cb_brew_screen_up_duration_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_time_raise(e);
    }
}

static void event_handler_cb_brew_screen_down_duration_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_time_lower(e);
    }
}

static void event_handler_cb_brew_screen_up_weight_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_time_raise(e);
    }
}

static void event_handler_cb_brew_screen_down_weight_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_time_lower(e);
    }
}

static void event_handler_cb_brew_screen_remove_volumetric_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_volumetric_delete(e);
    }
}

static void event_handler_cb_brew_screen_save_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_save(e);
    }
}

static void event_handler_cb_brew_screen_accept_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_accept(e);
    }
}

static void event_handler_cb_brew_screen_save_as_new_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_save_as_new(e);
    }
}

static void event_handler_cb_brew_screen_confirm_back_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_warning_back(e);
    }
}

static void event_handler_cb_brew_screen_confirm_ignore_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_warning_ignore(e);
    }
}

static void event_handler_cb_status_screen_status_screen(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_GESTURE) {
        e->user_data = (void *)0;
        action_on_screen_swipe(e);
    }
    if (event == LV_EVENT_SCREEN_LOADED) {
        e->user_data = (void *)0;
        action_on_screen_load(e);
    }
}

static void event_handler_cb_status_screen_pause_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_cancel(e);
    }
}

static void event_handler_cb_status_screen_check_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_cancel(e);
    }
}

static void event_handler_cb_status_screen_pause_button_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_cancel(e);
    }
}

static void event_handler_cb_status_screen_check_button_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_cancel(e);
    }
}

static void event_handler_cb_menu_screen_new_menu_screen_new(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_SCREEN_LOADED) {
        e->user_data = (void *)0;
        action_on_screen_load(e);
    }
}

static void event_handler_cb_menu_screen_new_btn_brew_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_brew_screen(e);
    }
}

static void event_handler_cb_menu_screen_new_btn_steam_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_steam_screen(e);
    }
}

static void event_handler_cb_menu_screen_new_btn_water_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_water_screen(e);
    }
}

static void event_handler_cb_menu_screen_new_btn_grind_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_grind_screen(e);
    }
}

static void event_handler_cb_menu_screen_new_btn_settings_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_info_screen(e);
    }
}

static void event_handler_cb_menu_screen_new_info_btn(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_info_screen(e);
    }
}

static void event_handler_cb_menu_screen_new_standby_btn(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_standby(e);
    }
}

static void event_handler_cb_steam_screen_steam_screen(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_SCREEN_LOADED) {
        e->user_data = (void *)0;
        action_on_screen_load(e);
    }
    if (event == LV_EVENT_GESTURE) {
        e->user_data = (void *)0;
        action_on_screen_swipe(e);
    }
}

static void event_handler_cb_steam_screen_steam_down_temp_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_steam_temp_lower(e);
    }
}

static void event_handler_cb_steam_screen_steam_up_temp_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_steam_temp_raise(e);
    }
}

static void event_handler_cb_steam_screen_steam_toggle(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 9, 4, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_simple_process_toggle(e);
    }
}

static void event_handler_cb_water_screen_water_screen(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_GESTURE) {
        e->user_data = (void *)0;
        action_on_screen_swipe(e);
    }
    if (event == LV_EVENT_SCREEN_LOADED) {
        e->user_data = (void *)0;
        action_on_screen_load(e);
    }
}

static void event_handler_cb_water_screen_water_down_temp_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_steam_temp_lower(e);
    }
}

static void event_handler_cb_water_screen_water_up_temp_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_steam_temp_raise(e);
    }
}

static void event_handler_cb_water_screen_water_start_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 9, 3, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_simple_process_toggle(e);
    }
}

static void event_handler_cb_grind_screen_grind_screen(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_SCREEN_LOADED) {
        e->user_data = (void *)0;
        action_on_screen_load(e);
    }
    if (event == LV_EVENT_GESTURE) {
        e->user_data = (void *)0;
        action_on_screen_swipe(e);
    }
}

static void event_handler_cb_grind_screen_grind_start_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 4, 3, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_grind_toggle(e);
    }
}

static void event_handler_cb_grind_screen_mode_switch1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 5, 4, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_LONG_PRESSED) {
        e->user_data = (void *)0;
        action_on_volumetric_hold(e);
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_volumetric_click(e);
    }
}

static void event_handler_cb_grind_screen_obj17(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 6, 3, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_grind_screen_obj18(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 7, 3, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_grind_screen_grind_down_weight_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_grind_time_lower(e);
    }
}

static void event_handler_cb_grind_screen_grind_up_weight_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_grind_time_raise(e);
    }
}

static void event_handler_cb_grind_screen_grind_down_duration_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_grind_time_lower(e);
    }
}

static void event_handler_cb_grind_screen_grind_up_duration_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_grind_time_raise(e);
    }
}

static void event_handler_cb_info_screen_info_screen(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_GESTURE) {
        e->user_data = (void *)0;
        action_on_screen_swipe(e);
    }
    if (event == LV_EVENT_SCREEN_LOADED) {
        e->user_data = (void *)0;
        action_on_screen_load(e);
    }
}

static void event_handler_cb_info_screen_info_menu_icon(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_menu_click(e);
    }
}

static void event_handler_cb_new_profile_screen_new_profile_screen(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_SCREEN_LOADED) {
        e->user_data = (void *)0;
        action_on_screen_load(e);
    }
    if (event == LV_EVENT_GESTURE) {
        e->user_data = (void *)0;
        action_on_screen_swipe(e);
    }
}

static void event_handler_cb_new_profile_screen_obj25(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 3, 3, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_new_profile_screen_obj38(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_detail_toggle(e);
    }
}

static void event_handler_cb_new_profile_screen_obj40(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_detail_toggle(e);
    }
}

static void event_handler_cb_new_profile_screen_profile_tile0(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 76, 3, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_tile_select(e);
    }
}

static void event_handler_cb_new_profile_screen_profile_tile1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 80, 3, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_tile_select(e);
    }
}

static void event_handler_cb_new_profile_screen_profile_tile2(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 84, 3, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_tile_select(e);
    }
}

static void event_handler_cb_new_profile_screen_profile_tile3(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 88, 3, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_tile_select(e);
    }
}

static void event_handler_cb_new_profile_screen_profile_layout_menu_button(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_layout_menu_open(e);
    }
}

static void event_handler_cb_new_profile_screen_select_profile_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_load(e);
    }
}

static void event_handler_cb_new_profile_screen_close_profile_selector(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_selector_close(e);
    }
}

static void event_handler_cb_new_profile_screen_previous_profile_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_previous_profile(e);
    }
}

static void event_handler_cb_new_profile_screen_next_profile_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_next_profile(e);
    }
}

static void event_handler_cb_new_profile_screen_profile_layout_menu(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_layout_menu_close(e);
    }
}

static void event_handler_cb_new_profile_screen_profile_layout_menu_single(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 116, 3, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_layout_single(e);
    }
}

static void event_handler_cb_new_profile_screen_obj91(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 117, 3, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_new_profile_screen_obj92(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 118, 3, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_new_profile_screen_profile_layout_menu_grid(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 119, 3, value, "Failed to assign Checked state");
        }
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_profile_layout_grid(e);
    }
}

static void event_handler_cb_new_profile_screen_obj93(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 120, 3, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_new_profile_screen_obj94(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 121, 3, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_welcome_screen_welcome_icon(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_welcome_continue(e);
    }
}

static void event_handler_cb_dials_temp_gauge(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_DRAW_POST) {
        e->user_data = (void *)0;
        action_on_meter_draw(e);
    }
}

static void event_handler_cb_dials_temp_gauge_full(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_DRAW_POST) {
        e->user_data = (void *)0;
        action_on_meter_draw(e);
    }
}

static void event_handler_cb_dials_pressure_gauge(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_DRAW_POST) {
        e->user_data = (void *)0;
        action_on_meter_draw(e);
    }
}

static void event_handler_cb_dials_standby_icon(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_standby(e);
    }
}

static void event_handler_cb_dials_menu_icon(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        action_on_menu_click(e);
    }
}

static void event_handler_cb_dials_temp_icon(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 5, 4, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_warnings_steam_switch_on(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 0, 4, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_warnings_scale_lost(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 2, 4, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_warnings_scale_battery(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 3, 4, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_warnings_flush_reminder(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 4, 4, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_warnings_water_low(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 5, 4, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_warnings_temp_unstable(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 6, 4, value, "Failed to assign Checked state");
        }
    }
}

static void event_handler_cb_warnings_clean_pending(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;

    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            bool value = lv_obj_has_state(ta, LV_STATE_CHECKED);
            assignBooleanProperty(flowState, 7, 4, value, "Failed to assign Checked state");
        }
    }
}

//
// Screens
//

void create_screen_standby_screen() {
    void *flowState = getFlowState(0, 0);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.standby_screen = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_add_event_cb(obj, event_handler_cb_standby_screen_standby_screen, LV_EVENT_ALL, flowState);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.obj3 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_logo);
            lv_img_set_zoom(obj, 255);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // touchIcon
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.touch_icon = obj;
            lv_obj_set_pos(obj, 0, 150);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_tap_48x48);
            lv_img_set_zoom(obj, 255);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // time
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.time = obj;
            lv_obj_set_pos(obj, 0, -150);
            lv_obj_set_size(obj, 150, LV_SIZE_CONTENT);
            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_34, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // standbyIcons
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.standby_icons = obj;
            lv_obj_set_pos(obj, 0, -210);
            lv_obj_set_size(obj, 300, 20);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // wifiIcon
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.wifi_icon = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_wifi_20x20);
                    lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // bluetoothIcon
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.bluetooth_icon = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_bluetooth_alt_20x20);
                    lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // updateIcon
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.update_icon = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_refresh_20x20);
                    lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
        {
            // status
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.status = obj;
            lv_obj_set_pos(obj, 0, 150);
            lv_obj_set_size(obj, 250, LV_SIZE_CONTENT);
            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_20, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // forgetControllerButton
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.forget_controller_button = obj;
            lv_obj_set_pos(obj, 0, 195);
            lv_obj_set_size(obj, 190, 36);
            lv_obj_add_event_cb(obj, event_handler_cb_standby_screen_forget_controller_button, LV_EVENT_ALL, flowState);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj4 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Pair new controller");
                }
            }
        }
    }

    tick_screen_standby_screen();
}

void delete_screen_standby_screen() {
    lv_obj_del(objects.standby_screen);
    objects.standby_screen = 0;
    objects.obj3 = 0;
    objects.touch_icon = 0;
    objects.time = 0;
    objects.standby_icons = 0;
    objects.wifi_icon = 0;
    objects.bluetooth_icon = 0;
    objects.update_icon = 0;
    objects.status = 0;
    objects.forget_controller_button = 0;
    objects.obj4 = 0;
    deletePageFlowState(0);
}

void tick_screen_standby_screen() {
    void *flowState = getFlowState(0, 0);
    (void)flowState;
    {
        bool new_val = evalBooleanProperty(flowState, 2, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.touch_icon, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.touch_icon;
            if (new_val) {
                lv_obj_add_flag(objects.touch_icon, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.touch_icon, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 3, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.time);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.time;
            lv_label_set_text(objects.time, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 3, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.time, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.time;
            if (new_val) {
                lv_obj_add_flag(objects.time, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.time, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.wifi_icon, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.wifi_icon;
            if (new_val) {
                lv_obj_add_flag(objects.wifi_icon, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.wifi_icon, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.bluetooth_icon, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.bluetooth_icon;
            if (new_val) {
                lv_obj_add_flag(objects.bluetooth_icon, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.bluetooth_icon, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 7, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.update_icon, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.update_icon;
            if (new_val) {
                lv_obj_add_flag(objects.update_icon, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.update_icon, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 8, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.status);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.status;
            lv_label_set_text(objects.status, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 8, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.status, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.status;
            if (new_val) {
                lv_obj_add_flag(objects.status, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.status, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 9, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.forget_controller_button, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.forget_controller_button;
            if (new_val) {
                lv_obj_add_flag(objects.forget_controller_button, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.forget_controller_button, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_brew_screen() {
    screen_brew_screen_state_t *state = &screen_brew_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 1);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.brew_screen = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_brew_screen, LV_EVENT_ALL, flowState);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // brewDials
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.brew_dials = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            create_user_widget_dials(obj, getFlowState(flowState, 0), 11, &state->brew_dials);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.obj5 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 360, 360);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj6 = obj;
                    lv_obj_set_pos(obj, 0, -140);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    // startButton
                    lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                    objects.start_button = obj;
                    lv_obj_set_pos(obj, 0, 130);
                    lv_obj_set_size(obj, 40, 40);
                    lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_play_40x40, NULL);
                    lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_start_button, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // controlContainer
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.control_container = obj;
                    lv_obj_set_pos(obj, 0, -19);
                    lv_obj_set_size(obj, 360, 214);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                                               LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM |
                                               LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // modeSwitch
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.mode_switch = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 180, 50);
                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_mode_switch, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR |
                                                       LV_OBJ_FLAG_SCROLL_CHAIN_VER | LV_OBJ_FLAG_SCROLL_ELASTIC |
                                                       LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_SPACE_AROUND, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // bluetoothScaleIcon
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.bluetooth_scale_icon = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_img_set_src(obj, &img_equality_40x40);
                                    lv_obj_set_style_img_recolor(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    // flowPredictionIcon
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.flow_prediction_icon = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_img_set_src(obj, &img_flowmeter);
                                    lv_obj_set_style_img_recolor(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    // weightLabel
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.weight_label = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 90, 24);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                                {
                                    // smartDoseCup
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.smart_dose_cup = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_img_set_src(obj, &img_dosing_cup_40x40);
                                    lv_img_set_size_mode(obj, LV_IMG_SIZE_MODE_REAL);
                                    lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_smart_dose_cup, LV_EVENT_ALL,
                                                        flowState);
                                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                                    lv_obj_set_style_img_recolor(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_width(obj, 40, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_height(obj, 40, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    // smartDosePortafilter
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.smart_dose_portafilter = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_img_set_src(obj, &img_portafilter_40x40);
                                    lv_img_set_size_mode(obj, LV_IMG_SIZE_MODE_REAL);
                                    lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_smart_dose_portafilter, LV_EVENT_ALL,
                                                        flowState);
                                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                                    lv_obj_set_style_img_recolor(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_width(obj, 40, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_height(obj, 40, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    // smartDoseManual
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.smart_dose_manual = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_img_set_src(obj, &img_coffee_beans_three_40x40);
                                    lv_img_set_size_mode(obj, LV_IMG_SIZE_MODE_REAL);
                                    lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_smart_dose_manual, LV_EVENT_ALL,
                                                        flowState);
                                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                                    lv_obj_set_style_img_recolor(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_width(obj, 40, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_height(obj, 40, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                        {
                            // profileInfo
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.profile_info = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 360, 120);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_SPACE_EVENLY, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_row(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_column(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj7 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text_static(obj, "Selected profile");
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 1769, 0);
                                    lv_obj_set_size(obj, 360, 40);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_START, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_column(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // profileSelectButton
                                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                                            objects.profile_select_button = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_dropdown_bar_40x40, NULL);
                                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_profile_select_button,
                                                                LV_EVENT_ALL, flowState);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            // profileName
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.profile_name = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_label_set_long_mode(obj, LV_LABEL_LONG_SCROLL_CIRCULAR);
                                            lv_obj_set_style_flex_grow(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_bg_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text(obj, "");
                                        }
                                        {
                                            // settingsButton
                                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                                            objects.settings_button = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_settings_40x40, NULL);
                                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_settings_button, LV_EVENT_ALL,
                                                                flowState);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                    }
                                }
                            }
                        }
                        {
                            // adjustments
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.adjustments = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 360, 120);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR |
                                                       LV_OBJ_FLAG_SCROLL_CHAIN_VER | LV_OBJ_FLAG_SCROLL_ELASTIC |
                                                       LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_START, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_START, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_START, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_row(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // tempContainer
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.temp_container = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 360, 50);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // targetTemp
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.target_temp = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 90, 30);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER,
                                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text(obj, "");
                                        }
                                        {
                                            // downTempButton
                                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                                            objects.down_temp_button = obj;
                                            lv_obj_set_pos(obj, -80, 0);
                                            lv_obj_set_size(obj, 40, 40);
                                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_minus_small_40x40, NULL);
                                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_down_temp_button, LV_EVENT_ALL,
                                                                flowState);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            // upTempButton
                                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                                            objects.up_temp_button = obj;
                                            lv_obj_set_pos(obj, 80, 0);
                                            lv_obj_set_size(obj, 40, 40);
                                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_plus_small_40x40, NULL);
                                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_up_temp_button, LV_EVENT_ALL,
                                                                flowState);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj8 = obj;
                                            lv_obj_set_pos(obj, -140, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_thermometer_half_40x40);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                    }
                                }
                                {
                                    // brewTargetTimeContainer
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.brew_target_time_container = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 360, 50);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR |
                                                               LV_OBJ_FLAG_SCROLL_CHAIN_VER | LV_OBJ_FLAG_SCROLL_ELASTIC |
                                                               LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // targetDuration
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.target_duration = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 90, 30);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER,
                                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text(obj, "");
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj9 = obj;
                                            lv_obj_set_pos(obj, -140, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_clock_40x40);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            // upDurationButton
                                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                                            objects.up_duration_button = obj;
                                            lv_obj_set_pos(obj, 80, 0);
                                            lv_obj_set_size(obj, 40, 40);
                                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_plus_small_40x40, NULL);
                                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_up_duration_button,
                                                                LV_EVENT_ALL, flowState);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            // downDurationButton
                                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                                            objects.down_duration_button = obj;
                                            lv_obj_set_pos(obj, -80, 0);
                                            lv_obj_set_size(obj, 40, 40);
                                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_minus_small_40x40, NULL);
                                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_down_duration_button,
                                                                LV_EVENT_ALL, flowState);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                    }
                                }
                                {
                                    // brewTargetWeightContainer
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.brew_target_weight_container = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 360, 50);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR |
                                                               LV_OBJ_FLAG_SCROLL_CHAIN_VER | LV_OBJ_FLAG_SCROLL_ELASTIC |
                                                               LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            // targetWeight_1
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.target_weight_1 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 90, 30);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER,
                                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text(obj, "");
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj10 = obj;
                                            lv_obj_set_pos(obj, -140, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_equality_40x40);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            // upWeightButton
                                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                                            objects.up_weight_button = obj;
                                            lv_obj_set_pos(obj, 80, 0);
                                            lv_obj_set_size(obj, 40, 40);
                                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_plus_small_40x40, NULL);
                                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_up_weight_button, LV_EVENT_ALL,
                                                                flowState);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            // downWeightButton
                                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                                            objects.down_weight_button = obj;
                                            lv_obj_set_pos(obj, -80, 0);
                                            lv_obj_set_size(obj, 40, 40);
                                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_minus_small_40x40, NULL);
                                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_down_weight_button,
                                                                LV_EVENT_ALL, flowState);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            // removeVolumetricButton
                                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                                            objects.remove_volumetric_button = obj;
                                            lv_obj_set_pos(obj, 140, 0);
                                            lv_obj_set_size(obj, 40, 40);
                                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_clock_future_past_40x40,
                                                              NULL);
                                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_remove_volumetric_button,
                                                                LV_EVENT_ALL, flowState);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                {
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.obj13 = obj;
                    lv_obj_set_pos(obj, 0, 130);
                    lv_obj_set_size(obj, 280, 45);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_SPACE_AROUND, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // saveButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.save_button = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 30, 30);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_disk_30x30, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_save_button, LV_EVENT_ALL, flowState);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_blend_mode(obj, LV_BLEND_MODE_NORMAL, LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_img_opa(obj, 125, LV_PART_MAIN | LV_STATE_DISABLED);
                        }
                        {
                            // acceptButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.accept_button = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 40, 40);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_check_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_accept_button, LV_EVENT_ALL, flowState);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // saveAsNewButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.save_as_new_button = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 30, 30);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_floppy_disks_30x30, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_save_as_new_button, LV_EVENT_ALL, flowState);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_opa(obj, 125, LV_PART_MAIN | LV_STATE_DISABLED);
                        }
                    }
                }
                {
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.obj0 = obj;
                    lv_obj_set_pos(obj, 0, 86);
                    lv_obj_set_size(obj, 220, 30);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    create_user_widget_warnings(obj, getFlowState(flowState, 40), 22);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
        {
            // confirmDialog
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.confirm_dialog = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 380, 380);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj11 = obj;
                    lv_obj_set_pos(obj, 0, -140);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Confirm");
                }
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj12 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 240, 160);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    // confirmBackButton
                    lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                    objects.confirm_back_button = obj;
                    lv_obj_set_pos(obj, -50, 130);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, 40);
                    lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_angle_left_40x40, NULL);
                    lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_confirm_back_button, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // confirmIgnoreButton
                    lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                    objects.confirm_ignore_button = obj;
                    lv_obj_set_pos(obj, 50, 130);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, 40);
                    lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_play_40x40, NULL);
                    lv_obj_add_event_cb(obj, event_handler_cb_brew_screen_confirm_ignore_button, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
    }

    tick_screen_brew_screen();
}

void delete_screen_brew_screen() {
    lv_obj_del(objects.brew_screen);
    objects.brew_screen = 0;
    objects.brew_dials = 0;
    objects.obj5 = 0;
    objects.obj6 = 0;
    objects.start_button = 0;
    objects.control_container = 0;
    objects.mode_switch = 0;
    objects.bluetooth_scale_icon = 0;
    objects.flow_prediction_icon = 0;
    objects.weight_label = 0;
    objects.smart_dose_cup = 0;
    objects.smart_dose_portafilter = 0;
    objects.smart_dose_manual = 0;
    objects.profile_info = 0;
    objects.obj7 = 0;
    objects.profile_select_button = 0;
    objects.profile_name = 0;
    objects.settings_button = 0;
    objects.adjustments = 0;
    objects.temp_container = 0;
    objects.target_temp = 0;
    objects.down_temp_button = 0;
    objects.up_temp_button = 0;
    objects.obj8 = 0;
    objects.brew_target_time_container = 0;
    objects.target_duration = 0;
    objects.obj9 = 0;
    objects.up_duration_button = 0;
    objects.down_duration_button = 0;
    objects.brew_target_weight_container = 0;
    objects.target_weight_1 = 0;
    objects.obj10 = 0;
    objects.up_weight_button = 0;
    objects.down_weight_button = 0;
    objects.remove_volumetric_button = 0;
    objects.obj13 = 0;
    objects.save_button = 0;
    objects.accept_button = 0;
    objects.save_as_new_button = 0;
    objects.obj0 = 0;
    objects.confirm_dialog = 0;
    objects.obj11 = 0;
    objects.obj12 = 0;
    objects.confirm_back_button = 0;
    objects.confirm_ignore_button = 0;
    screen_brew_screen_state.brew_dials.scale = 0;
    screen_brew_screen_state.brew_dials.indicator = 0;
    screen_brew_screen_state.brew_dials.indicator1 = 0;
    screen_brew_screen_state.brew_dials.indicator2 = 0;
    screen_brew_screen_state.brew_dials.scale1 = 0;
    screen_brew_screen_state.brew_dials.indicator3 = 0;
    screen_brew_screen_state.brew_dials.indicator4 = 0;
    screen_brew_screen_state.brew_dials.indicator5 = 0;
    screen_brew_screen_state.brew_dials.scale2 = 0;
    screen_brew_screen_state.brew_dials.indicator6 = 0;
    screen_brew_screen_state.brew_dials.indicator7 = 0;
    screen_brew_screen_state.brew_dials.indicator8 = 0;
    deletePageFlowState(1);
}

void tick_screen_brew_screen() {
    screen_brew_screen_state_t *state = &screen_brew_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 1);
    (void)flowState;
    tick_user_widget_dials(getFlowState(flowState, 0), 11, &state->brew_dials);
    {
        const char *new_val = evalTextProperty(flowState, 3, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj6);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj6;
            lv_label_set_text(objects.obj6, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 4, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.start_button, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.start_button;
            if (new_val) {
                lv_obj_add_flag(objects.start_button, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.start_button, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.mode_switch, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.mode_switch;
            if (new_val) {
                lv_obj_add_flag(objects.mode_switch, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.mode_switch, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 7, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.bluetooth_scale_icon, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.bluetooth_scale_icon;
            if (new_val) {
                lv_obj_add_flag(objects.bluetooth_scale_icon, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.bluetooth_scale_icon, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 8, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.flow_prediction_icon, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.flow_prediction_icon;
            if (new_val) {
                lv_obj_add_flag(objects.flow_prediction_icon, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.flow_prediction_icon, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 9, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.weight_label);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.weight_label;
            lv_label_set_text(objects.weight_label, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 10, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.smart_dose_cup, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.smart_dose_cup;
            if (new_val) {
                lv_obj_add_flag(objects.smart_dose_cup, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.smart_dose_cup, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 10, 4, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.smart_dose_cup, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.smart_dose_cup;
            if (new_val) {
                lv_obj_add_state(objects.smart_dose_cup, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.smart_dose_cup, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 11, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.smart_dose_portafilter, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.smart_dose_portafilter;
            if (new_val) {
                lv_obj_add_flag(objects.smart_dose_portafilter, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.smart_dose_portafilter, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 11, 4, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.smart_dose_portafilter, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.smart_dose_portafilter;
            if (new_val) {
                lv_obj_add_state(objects.smart_dose_portafilter, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.smart_dose_portafilter, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 12, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.smart_dose_manual, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.smart_dose_manual;
            if (new_val) {
                lv_obj_add_flag(objects.smart_dose_manual, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.smart_dose_manual, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 13, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.profile_info, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_info;
            if (new_val) {
                lv_obj_add_flag(objects.profile_info, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.profile_info, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 17, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.profile_name);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.profile_name;
            lv_label_set_text(objects.profile_name, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 19, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.adjustments, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.adjustments;
            if (new_val) {
                lv_obj_add_flag(objects.adjustments, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.adjustments, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 21, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_temp);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_temp;
            lv_label_set_text(objects.target_temp, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 25, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.brew_target_time_container, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.brew_target_time_container;
            if (new_val) {
                lv_obj_add_flag(objects.brew_target_time_container, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.brew_target_time_container, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 26, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_duration);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_duration;
            lv_label_set_text(objects.target_duration, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 30, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.brew_target_weight_container, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.brew_target_weight_container;
            if (new_val) {
                lv_obj_add_flag(objects.brew_target_weight_container, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.brew_target_weight_container, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 31, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_weight_1);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_weight_1;
            lv_label_set_text(objects.target_weight_1, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 36, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj13, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj13;
            if (new_val) {
                lv_obj_add_flag(objects.obj13, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj13, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 37, 3, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.save_button, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.save_button;
            if (new_val) {
                lv_obj_add_state(objects.save_button, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.save_button, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 39, 3, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.save_as_new_button, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.save_as_new_button;
            if (new_val) {
                lv_obj_add_state(objects.save_as_new_button, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.save_as_new_button, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    tick_user_widget_warnings(getFlowState(flowState, 40), 22);
    {
        bool new_val = evalBooleanProperty(flowState, 41, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.confirm_dialog, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.confirm_dialog;
            if (new_val) {
                lv_obj_add_flag(objects.confirm_dialog, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.confirm_dialog, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 43, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj12);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj12;
            lv_label_set_text(objects.obj12, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_status_screen() {
    screen_status_screen_state_t *state = &screen_status_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 2);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.status_screen = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_add_event_cb(obj, event_handler_cb_status_screen_status_screen, LV_EVENT_ALL, flowState);
    lv_obj_clear_flag(obj,
                      LV_OBJ_FLAG_CLICK_FOCUSABLE | LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_SNAPPABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
    lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
    lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
    add_style_screen_theme_color(obj);
    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // statusDials
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.status_dials = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            create_user_widget_dials(obj, getFlowState(flowState, 0), 30, &state->status_dials);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 400, 440);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                                       LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // progressView
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.progress_view = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 360, 360);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // pauseButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.pause_button = obj;
                            lv_obj_set_pos(obj, 0, 130);
                            lv_obj_set_size(obj, 40, 40);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_pause_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_status_screen_pause_button, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // processVolume
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.process_volume = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 180, 30);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // checkButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.check_button = obj;
                            lv_obj_set_pos(obj, 0, 130);
                            lv_obj_set_size(obj, 40, 40);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_check_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_status_screen_check_button, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // currentDuration
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.current_duration = obj;
                            lv_obj_set_pos(obj, 0, 70);
                            lv_obj_set_size(obj, 320, 50);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_34, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // targetDuration_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.target_duration_1 = obj;
                            lv_obj_set_pos(obj, 80, -120);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // targetWeight_2
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.target_weight_2 = obj;
                            lv_obj_set_pos(obj, 80, -120);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // targetTemp_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.target_temp_1 = obj;
                            lv_obj_set_pos(obj, -40, -120);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // Image7
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.image7 = obj;
                            lv_obj_set_pos(obj, -90, -120);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_img_set_src(obj, &img_thermometer_half_40x40);
                            lv_img_set_zoom(obj, 200);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_images_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // Image8
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.image8 = obj;
                            lv_obj_set_pos(obj, 25, -120);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_img_set_src(obj, &img_clock_40x40);
                            lv_img_set_zoom(obj, 200);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_images_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // Image9
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.image9 = obj;
                            lv_obj_set_pos(obj, 25, -120);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_img_set_src(obj, &img_equality_40x40);
                            lv_img_set_zoom(obj, 150);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_images_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // stepLabel
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.step_label = obj;
                            lv_obj_set_pos(obj, 0, -65);
                            lv_obj_set_size(obj, 200, 30);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_opa(obj, 408, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // phaseLabel
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.phase_label = obj;
                            lv_obj_set_pos(obj, 0, -40);
                            lv_obj_set_size(obj, 300, 30);
                            lv_label_set_long_mode(obj, LV_LABEL_LONG_SCROLL_CIRCULAR);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // phaseProgress
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.phase_progress = obj;
                            lv_obj_set_pos(obj, 0, 20);
                            lv_obj_set_size(obj, 320, 20);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_opa(obj, 408, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_grow(obj, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // barContainer
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.bar_container = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 320, 20);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj,
                                              LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_SPACE_EVENLY, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_START, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // brewBar
                                    lv_obj_t *obj = lv_bar_create(parent_obj);
                                    objects.brew_bar = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 100, 10);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                                    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                                    lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                                    lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                                    lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 408, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_grow(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][2]),
                                                              LV_PART_INDICATOR | LV_STATE_DEFAULT);
                                }
                            }
                        }
                    }
                }
                {
                    // chartView
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.chart_view = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 360, 455);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // currentDuration_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.current_duration_1 = obj;
                            lv_obj_set_pos(obj, 0, -155);
                            lv_obj_set_size(obj, 320, 40);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_34, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // phaseLabel_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.phase_label_1 = obj;
                            lv_obj_set_pos(obj, 0, -190);
                            lv_obj_set_size(obj, 200, 30);
                            lv_label_set_long_mode(obj, LV_LABEL_LONG_SCROLL_CIRCULAR);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // phaseProgressChart
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.phase_progress_chart = obj;
                            lv_obj_set_pos(obj, 0, 140);
                            lv_obj_set_size(obj, 320, 20);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_opa(obj, 408, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_grow(obj, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // shotChart
                            lv_obj_t *obj = lv_chart_create(parent_obj);
                            objects.shot_chart = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 340, 190);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_line_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // processVolume_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.process_volume_1 = obj;
                            lv_obj_set_pos(obj, 2, 140);
                            lv_obj_set_size(obj, 180, 30);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // chartLegend
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.chart_legend = obj;
                            lv_obj_set_pos(obj, 0, -115);
                            lv_obj_set_size(obj, 300, 20);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj,
                                              LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
                            lv_obj_set_scroll_dir(obj, LV_DIR_NONE);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_column(obj, 16, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // chartLegendTemp
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.chart_legend_temp = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_symbol, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                                {
                                    // chartLegendPressure
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.chart_legend_pressure = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_symbol, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                                {
                                    // chartLegendFlow
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.chart_legend_flow = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_symbol, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][2]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                                {
                                    // chartLegendWeight
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.chart_legend_weight = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_symbol, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][8]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                            }
                        }
                        {
                            // pauseButton_1
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.pause_button_1 = obj;
                            lv_obj_set_pos(obj, 0, 190);
                            lv_obj_set_size(obj, 40, 40);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_pause_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_status_screen_pause_button_1, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // checkButton_1
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.check_button_1 = obj;
                            lv_obj_set_pos(obj, 0, 190);
                            lv_obj_set_size(obj, 40, 40);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_check_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_status_screen_check_button_1, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                    }
                }
            }
        }
    }

    tick_screen_status_screen();
}

void delete_screen_status_screen() {
    lv_obj_del(objects.status_screen);
    objects.status_screen = 0;
    objects.status_dials = 0;
    objects.progress_view = 0;
    objects.pause_button = 0;
    objects.process_volume = 0;
    objects.check_button = 0;
    objects.current_duration = 0;
    objects.target_duration_1 = 0;
    objects.target_weight_2 = 0;
    objects.target_temp_1 = 0;
    objects.image7 = 0;
    objects.image8 = 0;
    objects.image9 = 0;
    objects.step_label = 0;
    objects.phase_label = 0;
    objects.phase_progress = 0;
    objects.bar_container = 0;
    objects.brew_bar = 0;
    objects.chart_view = 0;
    objects.current_duration_1 = 0;
    objects.phase_label_1 = 0;
    objects.phase_progress_chart = 0;
    objects.shot_chart = 0;
    objects.process_volume_1 = 0;
    objects.chart_legend = 0;
    objects.chart_legend_temp = 0;
    objects.chart_legend_pressure = 0;
    objects.chart_legend_flow = 0;
    objects.chart_legend_weight = 0;
    objects.pause_button_1 = 0;
    objects.check_button_1 = 0;
    screen_status_screen_state.status_dials.scale = 0;
    screen_status_screen_state.status_dials.indicator = 0;
    screen_status_screen_state.status_dials.indicator1 = 0;
    screen_status_screen_state.status_dials.indicator2 = 0;
    screen_status_screen_state.status_dials.scale1 = 0;
    screen_status_screen_state.status_dials.indicator3 = 0;
    screen_status_screen_state.status_dials.indicator4 = 0;
    screen_status_screen_state.status_dials.indicator5 = 0;
    screen_status_screen_state.status_dials.scale2 = 0;
    screen_status_screen_state.status_dials.indicator6 = 0;
    screen_status_screen_state.status_dials.indicator7 = 0;
    screen_status_screen_state.status_dials.indicator8 = 0;
    deletePageFlowState(2);
}

void tick_screen_status_screen() {
    screen_status_screen_state_t *state = &screen_status_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 2);
    (void)flowState;
    tick_user_widget_dials(getFlowState(flowState, 0), 30, &state->status_dials);
    {
        bool new_val = evalBooleanProperty(flowState, 3, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.progress_view, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.progress_view;
            if (new_val) {
                lv_obj_add_flag(objects.progress_view, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.progress_view, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 4, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.pause_button, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.pause_button;
            if (new_val) {
                lv_obj_add_flag(objects.pause_button, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.pause_button, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 5, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.process_volume);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.process_volume;
            lv_label_set_text(objects.process_volume, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.process_volume, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.process_volume;
            if (new_val) {
                lv_obj_add_flag(objects.process_volume, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.process_volume, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.check_button, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.check_button;
            if (new_val) {
                lv_obj_add_flag(objects.check_button, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.check_button, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 7, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.current_duration);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.current_duration;
            lv_label_set_text(objects.current_duration, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 8, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_duration_1);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_duration_1;
            lv_label_set_text(objects.target_duration_1, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 8, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.target_duration_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.target_duration_1;
            if (new_val) {
                lv_obj_add_flag(objects.target_duration_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.target_duration_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 9, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_weight_2);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_weight_2;
            lv_label_set_text(objects.target_weight_2, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 9, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.target_weight_2, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.target_weight_2;
            if (new_val) {
                lv_obj_add_flag(objects.target_weight_2, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.target_weight_2, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 10, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_temp_1);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_temp_1;
            lv_label_set_text(objects.target_temp_1, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 12, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.image8, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.image8;
            if (new_val) {
                lv_obj_add_flag(objects.image8, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.image8, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 13, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.image9, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.image9;
            if (new_val) {
                lv_obj_add_flag(objects.image9, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.image9, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 14, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.step_label);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.step_label;
            lv_label_set_text(objects.step_label, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 15, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.phase_label);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.phase_label;
            lv_label_set_text(objects.phase_label, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 16, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.phase_progress);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.phase_progress;
            lv_label_set_text(objects.phase_progress, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 16, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.phase_progress, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.phase_progress;
            if (new_val) {
                lv_obj_add_flag(objects.phase_progress, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.phase_progress, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 17, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.bar_container, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.bar_container;
            if (new_val) {
                lv_obj_add_flag(objects.bar_container, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.bar_container, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        int32_t new_val = evalIntegerProperty(flowState, 18, 3, "Failed to evaluate Value in Bar widget");
        int32_t cur_val = lv_bar_get_value(objects.brew_bar);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.brew_bar;
            lv_bar_set_value(objects.brew_bar, new_val, LV_ANIM_OFF);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 19, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.chart_view, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.chart_view;
            if (new_val) {
                lv_obj_add_flag(objects.chart_view, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.chart_view, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 20, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.current_duration_1);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.current_duration_1;
            lv_label_set_text(objects.current_duration_1, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 21, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.phase_label_1);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.phase_label_1;
            lv_label_set_text(objects.phase_label_1, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 22, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.phase_progress_chart);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.phase_progress_chart;
            lv_label_set_text(objects.phase_progress_chart, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 22, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.phase_progress_chart, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.phase_progress_chart;
            if (new_val) {
                lv_obj_add_flag(objects.phase_progress_chart, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.phase_progress_chart, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 24, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.process_volume_1);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.process_volume_1;
            lv_label_set_text(objects.process_volume_1, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 24, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.process_volume_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.process_volume_1;
            if (new_val) {
                lv_obj_add_flag(objects.process_volume_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.process_volume_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 26, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.chart_legend_temp);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.chart_legend_temp;
            lv_label_set_text(objects.chart_legend_temp, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 26, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.chart_legend_temp, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.chart_legend_temp;
            if (new_val) {
                lv_obj_add_flag(objects.chart_legend_temp, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.chart_legend_temp, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 27, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.chart_legend_pressure);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.chart_legend_pressure;
            lv_label_set_text(objects.chart_legend_pressure, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 28, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.chart_legend_flow);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.chart_legend_flow;
            lv_label_set_text(objects.chart_legend_flow, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 29, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.chart_legend_weight);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.chart_legend_weight;
            lv_label_set_text(objects.chart_legend_weight, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 29, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.chart_legend_weight, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.chart_legend_weight;
            if (new_val) {
                lv_obj_add_flag(objects.chart_legend_weight, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.chart_legend_weight, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 30, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.pause_button_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.pause_button_1;
            if (new_val) {
                lv_obj_add_flag(objects.pause_button_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.pause_button_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 31, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.check_button_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.check_button_1;
            if (new_val) {
                lv_obj_add_flag(objects.check_button_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.check_button_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_menu_screen_new() {
    screen_menu_screen_new_state_t *state = &screen_menu_screen_new_state;
    (void)state;
    void *flowState = getFlowState(0, 3);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.menu_screen_new = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_add_event_cb(obj, event_handler_cb_menu_screen_new_menu_screen_new, LV_EVENT_ALL, flowState);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM |
                               LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER);
    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // newMenuDials
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.new_menu_dials = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            create_user_widget_dials(obj, getFlowState(flowState, 0), 41, &state->new_menu_dials);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_CHECKED);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 30, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 30, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_left(obj, 30, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 30, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // btnBrew_1
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.btn_brew_1 = obj;
                    lv_obj_set_pos(obj, -138, -45);
                    lv_obj_set_size(obj, 120, 120);
                    lv_obj_add_event_cb(obj, event_handler_cb_menu_screen_new_btn_brew_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_src(obj, &img_mug_hot_alt_80x80, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                    LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // btnSteam_1
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.btn_steam_1 = obj;
                    lv_obj_set_pos(obj, 0, -145);
                    lv_obj_set_size(obj, 120, 120);
                    lv_obj_add_event_cb(obj, event_handler_cb_menu_screen_new_btn_steam_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_src(obj, &img_wind_80x80, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                    LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // btnWater_1
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.btn_water_1 = obj;
                    lv_obj_set_pos(obj, 138, -45);
                    lv_obj_set_size(obj, 120, 120);
                    lv_obj_add_event_cb(obj, event_handler_cb_menu_screen_new_btn_water_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_src(obj, &img_raindrops_80x80, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                    LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // btnGrind_1
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.btn_grind_1 = obj;
                    lv_obj_set_pos(obj, 85, 117);
                    lv_obj_set_size(obj, 120, 120);
                    lv_obj_add_event_cb(obj, event_handler_cb_menu_screen_new_btn_grind_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_src(obj, &img_coffee_bean_80x80, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                    LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // btnSettings_1
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.btn_settings_1 = obj;
                    lv_obj_set_pos(obj, -85, 117);
                    lv_obj_set_size(obj, 120, 120);
                    lv_obj_add_event_cb(obj, event_handler_cb_menu_screen_new_btn_settings_1, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_ADV_HITTEST | LV_OBJ_FLAG_HIDDEN);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_src(obj, &img_settings_80x80, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                    LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
        {
            // statusIcons
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.status_icons = obj;
            lv_obj_set_pos(obj, 0, -210);
            lv_obj_set_size(obj, 200, 20);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_column(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_row(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.obj14 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_wifi_20x20);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.obj15 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_bluetooth_alt_20x20);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.obj16 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_refresh_20x20);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
        {
            // infoBtn
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.info_btn = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_info_40x40);
            lv_obj_add_event_cb(obj, event_handler_cb_menu_screen_new_info_btn, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // standbyBtn
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.standby_btn = obj;
            lv_obj_set_pos(obj, 0, 210);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_power_40x40);
            lv_obj_add_event_cb(obj, event_handler_cb_menu_screen_new_standby_btn, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.obj1 = obj;
            lv_obj_set_pos(obj, 0, -50);
            lv_obj_set_size(obj, 220, 30);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            create_user_widget_warnings(obj, getFlowState(flowState, 14), 52);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }

    tick_screen_menu_screen_new();
}

void delete_screen_menu_screen_new() {
    lv_obj_del(objects.menu_screen_new);
    objects.menu_screen_new = 0;
    objects.new_menu_dials = 0;
    objects.btn_brew_1 = 0;
    objects.btn_steam_1 = 0;
    objects.btn_water_1 = 0;
    objects.btn_grind_1 = 0;
    objects.btn_settings_1 = 0;
    objects.status_icons = 0;
    objects.obj14 = 0;
    objects.obj15 = 0;
    objects.obj16 = 0;
    objects.info_btn = 0;
    objects.standby_btn = 0;
    objects.obj1 = 0;
    screen_menu_screen_new_state.new_menu_dials.scale = 0;
    screen_menu_screen_new_state.new_menu_dials.indicator = 0;
    screen_menu_screen_new_state.new_menu_dials.indicator1 = 0;
    screen_menu_screen_new_state.new_menu_dials.indicator2 = 0;
    screen_menu_screen_new_state.new_menu_dials.scale1 = 0;
    screen_menu_screen_new_state.new_menu_dials.indicator3 = 0;
    screen_menu_screen_new_state.new_menu_dials.indicator4 = 0;
    screen_menu_screen_new_state.new_menu_dials.indicator5 = 0;
    screen_menu_screen_new_state.new_menu_dials.scale2 = 0;
    screen_menu_screen_new_state.new_menu_dials.indicator6 = 0;
    screen_menu_screen_new_state.new_menu_dials.indicator7 = 0;
    screen_menu_screen_new_state.new_menu_dials.indicator8 = 0;
    deletePageFlowState(3);
}

void tick_screen_menu_screen_new() {
    screen_menu_screen_new_state_t *state = &screen_menu_screen_new_state;
    (void)state;
    void *flowState = getFlowState(0, 3);
    (void)flowState;
    tick_user_widget_dials(getFlowState(flowState, 0), 41, &state->new_menu_dials);
    {
        bool new_val = evalBooleanProperty(flowState, 5, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.btn_water_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.btn_water_1;
            if (new_val) {
                lv_obj_add_flag(objects.btn_water_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.btn_water_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.btn_grind_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.btn_grind_1;
            if (new_val) {
                lv_obj_add_flag(objects.btn_grind_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.btn_grind_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 8, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.status_icons, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.status_icons;
            if (new_val) {
                lv_obj_add_flag(objects.status_icons, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.status_icons, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 9, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj14, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj14;
            if (new_val) {
                lv_obj_add_flag(objects.obj14, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj14, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 10, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj15, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj15;
            if (new_val) {
                lv_obj_add_flag(objects.obj15, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj15, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 11, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj16, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj16;
            if (new_val) {
                lv_obj_add_flag(objects.obj16, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj16, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    tick_user_widget_warnings(getFlowState(flowState, 14), 52);
}

void create_screen_steam_screen() {
    screen_steam_screen_state_t *state = &screen_steam_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 4);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.steam_screen = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_add_event_cb(obj, event_handler_cb_steam_screen_steam_screen, LV_EVENT_ALL, flowState);
    lv_obj_clear_flag(obj,
                      LV_OBJ_FLAG_CLICK_FOCUSABLE | LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_SNAPPABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
    lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
    lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
    add_style_screen_theme_color(obj);
    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // steamDials
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.steam_dials = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            create_user_widget_dials(obj, getFlowState(flowState, 0), 60, &state->steam_dials);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                                       LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 360, 360);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_ANY | LV_STATE_DEFAULT);
            lv_obj_set_style_border_opa(obj, 0, LV_PART_ANY | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // mainLabel5
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.main_label5 = obj;
                    lv_obj_set_pos(obj, 0, -140);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    add_style_text_theme_color(obj);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Steam");
                }
                {
                    // Image5_1
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.image5_1 = obj;
                    lv_obj_set_pos(obj, 0, -79);
                    lv_obj_set_size(obj, 40, 40);
                    lv_img_set_src(obj, &img_thermometer_half_40x40);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                    lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                    lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                    lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                    add_style_images_theme_color(obj);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 360, 300);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // targetTemp2
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.target_temp2 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 90, 30);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // steamDownTempButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.steam_down_temp_button = obj;
                            lv_obj_set_pos(obj, -90, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_minus_small_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_steam_screen_steam_down_temp_button, LV_EVENT_ALL,
                                                flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // steamUpTempButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.steam_up_temp_button = obj;
                            lv_obj_set_pos(obj, 90, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_plus_small_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_steam_screen_steam_up_temp_button, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                    }
                }
                {
                    // steamToggle
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.steam_toggle = obj;
                    lv_obj_set_pos(obj, 0, 130);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_wind_40x40);
                    lv_obj_add_event_cb(obj, event_handler_cb_steam_screen_steam_toggle, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 LV_PART_MAIN | LV_STATE_CHECKED);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_CHECKED);
                }
            }
        }
    }

    tick_screen_steam_screen();
}

void delete_screen_steam_screen() {
    lv_obj_del(objects.steam_screen);
    objects.steam_screen = 0;
    objects.steam_dials = 0;
    objects.main_label5 = 0;
    objects.image5_1 = 0;
    objects.target_temp2 = 0;
    objects.steam_down_temp_button = 0;
    objects.steam_up_temp_button = 0;
    objects.steam_toggle = 0;
    screen_steam_screen_state.steam_dials.scale = 0;
    screen_steam_screen_state.steam_dials.indicator = 0;
    screen_steam_screen_state.steam_dials.indicator1 = 0;
    screen_steam_screen_state.steam_dials.indicator2 = 0;
    screen_steam_screen_state.steam_dials.scale1 = 0;
    screen_steam_screen_state.steam_dials.indicator3 = 0;
    screen_steam_screen_state.steam_dials.indicator4 = 0;
    screen_steam_screen_state.steam_dials.indicator5 = 0;
    screen_steam_screen_state.steam_dials.scale2 = 0;
    screen_steam_screen_state.steam_dials.indicator6 = 0;
    screen_steam_screen_state.steam_dials.indicator7 = 0;
    screen_steam_screen_state.steam_dials.indicator8 = 0;
    deletePageFlowState(4);
}

void tick_screen_steam_screen() {
    screen_steam_screen_state_t *state = &screen_steam_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 4);
    (void)flowState;
    tick_user_widget_dials(getFlowState(flowState, 0), 60, &state->steam_dials);
    {
        const char *new_val = evalTextProperty(flowState, 6, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_temp2);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_temp2;
            lv_label_set_text(objects.target_temp2, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 7, 3, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.steam_down_temp_button, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.steam_down_temp_button;
            if (new_val) {
                lv_obj_add_state(objects.steam_down_temp_button, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.steam_down_temp_button, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 8, 3, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.steam_up_temp_button, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.steam_up_temp_button;
            if (new_val) {
                lv_obj_add_state(objects.steam_up_temp_button, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.steam_up_temp_button, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 9, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.steam_toggle, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.steam_toggle;
            if (new_val) {
                lv_obj_add_flag(objects.steam_toggle, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.steam_toggle, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 9, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.steam_toggle, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.steam_toggle;
            if (new_val) {
                lv_obj_add_state(objects.steam_toggle, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.steam_toggle, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_water_screen() {
    screen_water_screen_state_t *state = &screen_water_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 5);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.water_screen = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_add_event_cb(obj, event_handler_cb_water_screen_water_screen, LV_EVENT_ALL, flowState);
    lv_obj_clear_flag(obj,
                      LV_OBJ_FLAG_CLICK_FOCUSABLE | LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_SNAPPABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
    lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
    lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
    add_style_screen_theme_color(obj);
    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // waterDials
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.water_dials = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            create_user_widget_dials(obj, getFlowState(flowState, 0), 71, &state->water_dials);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                                       LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 360, 360);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // mainLabel6
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.main_label6 = obj;
                    lv_obj_set_pos(obj, 0, -140);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    add_style_text_theme_color(obj);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Water");
                }
                {
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 360, 360);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // waterDownTempButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.water_down_temp_button = obj;
                            lv_obj_set_pos(obj, -90, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_minus_small_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_water_screen_water_down_temp_button, LV_EVENT_ALL,
                                                flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // targetTemp3
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.target_temp3 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 90, 30);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // Image10
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.image10 = obj;
                            lv_obj_set_pos(obj, 0, -79);
                            lv_obj_set_size(obj, 40, 40);
                            lv_img_set_src(obj, &img_thermometer_half_40x40);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            add_style_images_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // waterUpTempButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.water_up_temp_button = obj;
                            lv_obj_set_pos(obj, 90, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_plus_small_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_water_screen_water_up_temp_button, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                    }
                }
                {
                    // waterStartButton
                    lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                    objects.water_start_button = obj;
                    lv_obj_set_pos(obj, 0, 130);
                    lv_obj_set_size(obj, 40, 40);
                    lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_play_40x40, NULL);
                    lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_CHECKED_RELEASED, NULL, &img_pause_40x40, NULL);
                    lv_obj_add_event_cb(obj, event_handler_cb_water_screen_water_start_button, LV_EVENT_ALL, flowState);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
    }

    tick_screen_water_screen();
}

void delete_screen_water_screen() {
    lv_obj_del(objects.water_screen);
    objects.water_screen = 0;
    objects.water_dials = 0;
    objects.main_label6 = 0;
    objects.water_down_temp_button = 0;
    objects.target_temp3 = 0;
    objects.image10 = 0;
    objects.water_up_temp_button = 0;
    objects.water_start_button = 0;
    screen_water_screen_state.water_dials.scale = 0;
    screen_water_screen_state.water_dials.indicator = 0;
    screen_water_screen_state.water_dials.indicator1 = 0;
    screen_water_screen_state.water_dials.indicator2 = 0;
    screen_water_screen_state.water_dials.scale1 = 0;
    screen_water_screen_state.water_dials.indicator3 = 0;
    screen_water_screen_state.water_dials.indicator4 = 0;
    screen_water_screen_state.water_dials.indicator5 = 0;
    screen_water_screen_state.water_dials.scale2 = 0;
    screen_water_screen_state.water_dials.indicator6 = 0;
    screen_water_screen_state.water_dials.indicator7 = 0;
    screen_water_screen_state.water_dials.indicator8 = 0;
    deletePageFlowState(5);
}

void tick_screen_water_screen() {
    screen_water_screen_state_t *state = &screen_water_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 5);
    (void)flowState;
    tick_user_widget_dials(getFlowState(flowState, 0), 71, &state->water_dials);
    {
        const char *new_val = evalTextProperty(flowState, 6, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_temp3);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_temp3;
            lv_label_set_text(objects.target_temp3, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 9, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.water_start_button, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.water_start_button;
            if (new_val) {
                lv_obj_add_state(objects.water_start_button, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.water_start_button, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_grind_screen() {
    screen_grind_screen_state_t *state = &screen_grind_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 6);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.grind_screen = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_add_event_cb(obj, event_handler_cb_grind_screen_grind_screen, LV_EVENT_ALL, flowState);
    lv_obj_clear_flag(obj,
                      LV_OBJ_FLAG_CLICK_FOCUSABLE | LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_SNAPPABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
    lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
    lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
    add_style_screen_theme_color(obj);
    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                              LV_PART_MAIN | LV_STATE_CHECKED);
    {
        lv_obj_t *parent_obj = obj;
        {
            // grindDials
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.grind_dials = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            create_user_widget_dials(obj, getFlowState(flowState, 0), 82, &state->grind_dials);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                                       LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            lv_obj_set_pos(obj, 0, 8);
            lv_obj_set_size(obj, 360, 360);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // mainLabel4
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.main_label4 = obj;
                    lv_obj_set_pos(obj, 0, -140);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    add_style_text_theme_color(obj);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Grind");
                }
                {
                    // grindStartButton
                    lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                    objects.grind_start_button = obj;
                    lv_obj_set_pos(obj, 0, 130);
                    lv_obj_set_size(obj, 40, 40);
                    lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_play_40x40, NULL);
                    lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_CHECKED_RELEASED, NULL, &img_pause_40x40, NULL);
                    lv_obj_add_event_cb(obj, event_handler_cb_grind_screen_grind_start_button, LV_EVENT_ALL, flowState);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // modeSwitch1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.mode_switch1 = obj;
                    lv_obj_set_pos(obj, -1, -80);
                    lv_obj_set_size(obj, 160, 50);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_grind_screen_mode_switch1, LV_EVENT_ALL, flowState);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_SPACE_EVENLY, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                              LV_PART_MAIN | LV_STATE_CHECKED);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.obj17 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 40);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_equality_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_grind_screen_obj17, LV_EVENT_ALL, flowState);
                            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                         LV_PART_MAIN | LV_STATE_CHECKED);
                        }
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.obj18 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_add_event_cb(obj, event_handler_cb_grind_screen_obj18, LV_EVENT_ALL, flowState);
                            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                        LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_label_set_text(obj, "");
                        }
                    }
                }
                {
                    // targetWeight
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.target_weight = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 300, 50);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                    lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                    lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                    lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // targetDuration3_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.target_duration3_1 = obj;
                            lv_obj_set_pos(obj, 30, 0);
                            lv_obj_set_size(obj, 90, 30);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // targetSymbol_1
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.target_symbol_1 = obj;
                            lv_obj_set_pos(obj, -120, 0);
                            lv_obj_set_size(obj, 40, 40);
                            lv_img_set_src(obj, &img_equality_40x40);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            add_style_images_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // grindDownWeightButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.grind_down_weight_button = obj;
                            lv_obj_set_pos(obj, -60, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_minus_small_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_grind_screen_grind_down_weight_button, LV_EVENT_ALL,
                                                flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // grindUpWeightButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.grind_up_weight_button = obj;
                            lv_obj_set_pos(obj, 120, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_plus_small_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_grind_screen_grind_up_weight_button, LV_EVENT_ALL,
                                                flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                    }
                }
                {
                    // targetTime
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.target_time = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 300, 50);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                    lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                    lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                    lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // targetDuration3
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.target_duration3 = obj;
                            lv_obj_set_pos(obj, 30, 0);
                            lv_obj_set_size(obj, 90, 30);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            add_style_text_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // targetSymbol
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.target_symbol = obj;
                            lv_obj_set_pos(obj, -120, 0);
                            lv_obj_set_size(obj, 40, 40);
                            lv_img_set_src(obj, &img_clock_40x40);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            add_style_images_theme_color(obj);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // grindDownDurationButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.grind_down_duration_button = obj;
                            lv_obj_set_pos(obj, -60, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_minus_small_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_grind_screen_grind_down_duration_button, LV_EVENT_ALL,
                                                flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // grindUpDurationButton
                            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
                            objects.grind_up_duration_button = obj;
                            lv_obj_set_pos(obj, 120, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
                            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_plus_small_40x40, NULL);
                            lv_obj_add_event_cb(obj, event_handler_cb_grind_screen_grind_up_duration_button, LV_EVENT_ALL,
                                                flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
                            lv_obj_set_scroll_dir(obj, LV_DIR_ALL);
                            lv_obj_set_scroll_snap_x(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_scroll_snap_y(obj, LV_SCROLL_SNAP_NONE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                    }
                }
            }
        }
    }

    tick_screen_grind_screen();
}

void delete_screen_grind_screen() {
    lv_obj_del(objects.grind_screen);
    objects.grind_screen = 0;
    objects.grind_dials = 0;
    objects.main_label4 = 0;
    objects.grind_start_button = 0;
    objects.mode_switch1 = 0;
    objects.obj17 = 0;
    objects.obj18 = 0;
    objects.target_weight = 0;
    objects.target_duration3_1 = 0;
    objects.target_symbol_1 = 0;
    objects.grind_down_weight_button = 0;
    objects.grind_up_weight_button = 0;
    objects.target_time = 0;
    objects.target_duration3 = 0;
    objects.target_symbol = 0;
    objects.grind_down_duration_button = 0;
    objects.grind_up_duration_button = 0;
    screen_grind_screen_state.grind_dials.scale = 0;
    screen_grind_screen_state.grind_dials.indicator = 0;
    screen_grind_screen_state.grind_dials.indicator1 = 0;
    screen_grind_screen_state.grind_dials.indicator2 = 0;
    screen_grind_screen_state.grind_dials.scale1 = 0;
    screen_grind_screen_state.grind_dials.indicator3 = 0;
    screen_grind_screen_state.grind_dials.indicator4 = 0;
    screen_grind_screen_state.grind_dials.indicator5 = 0;
    screen_grind_screen_state.grind_dials.scale2 = 0;
    screen_grind_screen_state.grind_dials.indicator6 = 0;
    screen_grind_screen_state.grind_dials.indicator7 = 0;
    screen_grind_screen_state.grind_dials.indicator8 = 0;
    deletePageFlowState(6);
}

void tick_screen_grind_screen() {
    screen_grind_screen_state_t *state = &screen_grind_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 6);
    (void)flowState;
    tick_user_widget_dials(getFlowState(flowState, 0), 82, &state->grind_dials);
    {
        bool new_val = evalBooleanProperty(flowState, 4, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.grind_start_button, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.grind_start_button;
            if (new_val) {
                lv_obj_add_state(objects.grind_start_button, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.grind_start_button, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.mode_switch1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.mode_switch1;
            if (new_val) {
                lv_obj_add_flag(objects.mode_switch1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.mode_switch1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.mode_switch1, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.mode_switch1;
            if (new_val) {
                lv_obj_add_state(objects.mode_switch1, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.mode_switch1, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.obj17, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj17;
            if (new_val) {
                lv_obj_add_state(objects.obj17, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.obj17, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 7, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj18);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj18;
            lv_label_set_text(objects.obj18, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 7, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.obj18, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj18;
            if (new_val) {
                lv_obj_add_state(objects.obj18, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.obj18, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 8, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.target_weight, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.target_weight;
            if (new_val) {
                lv_obj_add_flag(objects.target_weight, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.target_weight, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 9, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_duration3_1);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_duration3_1;
            lv_label_set_text(objects.target_duration3_1, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 13, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.target_time, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.target_time;
            if (new_val) {
                lv_obj_add_flag(objects.target_time, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.target_time, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 14, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.target_duration3);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.target_duration3;
            lv_label_set_text(objects.target_duration3, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_info_screen() {
    screen_info_screen_state_t *state = &screen_info_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 7);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.info_screen = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_add_event_cb(obj, event_handler_cb_info_screen_info_screen, LV_EVENT_ALL, flowState);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.obj2 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            create_user_widget_dials(obj, getFlowState(flowState, 0), 93, &state->dials1_state);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.obj19 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 400, 400);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 200, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // standbyIcons_1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.standby_icons_1 = obj;
                    lv_obj_set_pos(obj, 0, -210);
                    lv_obj_set_size(obj, 300, 20);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // wifiIcon_1
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.wifi_icon_1 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_img_set_src(obj, &img_wifi_20x20);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // bluetoothIcon_1
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.bluetooth_icon_1 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_img_set_src(obj, &img_bluetooth_alt_20x20);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            // updateIcon_1
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.update_icon_1 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_img_set_src(obj, &img_refresh_20x20);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                         LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                    }
                }
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj20 = obj;
                    lv_obj_set_pos(obj, 0, -130);
                    lv_obj_set_size(obj, 250, LV_SIZE_CONTENT);
                    lv_label_set_long_mode(obj, LV_LABEL_LONG_SCROLL_CIRCULAR);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj21 = obj;
                    lv_obj_set_pos(obj, 0, -90);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Network");
                }
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj22 = obj;
                    lv_obj_set_pos(obj, 1, -60);
                    lv_obj_set_size(obj, 300, LV_SIZE_CONTENT);
                    lv_label_set_long_mode(obj, LV_LABEL_LONG_SCROLL_CIRCULAR);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj23 = obj;
                    lv_obj_set_pos(obj, 0, -160);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Version");
                }
                {
                    // qrcode
                    lv_obj_t *obj =
                        lv_qrcode_create(parent_obj, 160, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                         lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]));
                    objects.qrcode = obj;
                    lv_obj_set_pos(obj, 0, 80);
                    lv_obj_set_size(obj, 160, 160);
                    lv_qrcode_update(obj, "WIFI:S:GaggiMate;;;;", 20);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj24 = obj;
                    lv_obj_set_pos(obj, 0, -20);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_letter_space(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // infoMenuIcon
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.info_menu_icon = obj;
            lv_obj_set_pos(obj, 0, 210);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_angle_up_40x40);
            lv_obj_add_event_cb(obj, event_handler_cb_info_screen_info_menu_icon, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }

    tick_screen_info_screen();
}

void delete_screen_info_screen() {
    lv_obj_del(objects.info_screen);
    objects.info_screen = 0;
    objects.obj2 = 0;
    objects.obj19 = 0;
    objects.standby_icons_1 = 0;
    objects.wifi_icon_1 = 0;
    objects.bluetooth_icon_1 = 0;
    objects.update_icon_1 = 0;
    objects.obj20 = 0;
    objects.obj21 = 0;
    objects.obj22 = 0;
    objects.obj23 = 0;
    objects.qrcode = 0;
    objects.obj24 = 0;
    objects.info_menu_icon = 0;
    screen_info_screen_state.dials1_state.scale = 0;
    screen_info_screen_state.dials1_state.indicator = 0;
    screen_info_screen_state.dials1_state.indicator1 = 0;
    screen_info_screen_state.dials1_state.indicator2 = 0;
    screen_info_screen_state.dials1_state.scale1 = 0;
    screen_info_screen_state.dials1_state.indicator3 = 0;
    screen_info_screen_state.dials1_state.indicator4 = 0;
    screen_info_screen_state.dials1_state.indicator5 = 0;
    screen_info_screen_state.dials1_state.scale2 = 0;
    screen_info_screen_state.dials1_state.indicator6 = 0;
    screen_info_screen_state.dials1_state.indicator7 = 0;
    screen_info_screen_state.dials1_state.indicator8 = 0;
    deletePageFlowState(7);
}

void tick_screen_info_screen() {
    screen_info_screen_state_t *state = &screen_info_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 7);
    (void)flowState;
    tick_user_widget_dials(getFlowState(flowState, 0), 93, &state->dials1_state);
    {
        bool new_val = evalBooleanProperty(flowState, 4, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.wifi_icon_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.wifi_icon_1;
            if (new_val) {
                lv_obj_add_flag(objects.wifi_icon_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.wifi_icon_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.bluetooth_icon_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.bluetooth_icon_1;
            if (new_val) {
                lv_obj_add_flag(objects.bluetooth_icon_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.bluetooth_icon_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.update_icon_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.update_icon_1;
            if (new_val) {
                lv_obj_add_flag(objects.update_icon_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.update_icon_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 7, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj20);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj20;
            lv_label_set_text(objects.obj20, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 9, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj22);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj22;
            lv_label_set_text(objects.obj22, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 11, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.qrcode, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.qrcode;
            if (new_val) {
                lv_obj_add_flag(objects.qrcode, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.qrcode, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 12, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj24);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj24;
            lv_label_set_text(objects.obj24, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 12, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj24, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj24;
            if (new_val) {
                lv_obj_add_flag(objects.obj24, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj24, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_new_profile_screen() {
    screen_new_profile_screen_state_t *state = &screen_new_profile_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 8);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.new_profile_screen = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_new_profile_screen, LV_EVENT_ALL, flowState);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // profileDials_1
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.profile_dials_1 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            create_user_widget_dials(obj, getFlowState(flowState, 0), 104, &state->profile_dials_1);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // singleView
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.single_view = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj25 = obj;
                    lv_obj_set_pos(obj, 0, -173);
                    lv_obj_set_size(obj, 260, LV_SIZE_CONTENT);
                    lv_label_set_long_mode(obj, LV_LABEL_LONG_SCROLL_CIRCULAR);
                    lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_obj25, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_letter_space(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                                LV_PART_MAIN | LV_STATE_CHECKED);
                    lv_label_set_text(obj, "");
                }
                {
                    // profileDetails
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.profile_details = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 480, 480);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // simplePreview
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.simple_preview = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 300, 300);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 30, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj,
                                                          lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, -100);
                                    lv_obj_set_size(obj, 200, 40);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj26 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_thermometer_half_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj27 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 100, LV_SIZE_CONTENT);
                                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER,
                                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text(obj, "");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, -60);
                                    lv_obj_set_size(obj, 200, 40);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj28 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_clock_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj29 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_equality_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj30 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, 100, LV_SIZE_CONTENT);
                                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER,
                                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text(obj, "");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, 60);
                                    lv_obj_set_size(obj, 300, 112);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_SPACE_EVENLY,
                                                                     LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj31 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER,
                                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text(obj, "");
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj32 = obj;
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER,
                                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text(obj, "");
                                        }
                                    }
                                }
                            }
                        }
                        {
                            // chartPreview
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.chart_preview = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 300, 300);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 30, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj,
                                                          lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // profileTempTime_1
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.profile_temp_time_1 = obj;
                                    lv_obj_set_pos(obj, 0, -115);
                                    lv_obj_set_size(obj, 260, 30);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR |
                                                               LV_OBJ_FLAG_SCROLL_CHAIN_VER | LV_OBJ_FLAG_SCROLL_ELASTIC |
                                                               LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
                                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            lv_obj_set_pos(obj, -2769, -6077);
                                            lv_obj_set_size(obj, 116, 44);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER,
                                                                             LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER,
                                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER,
                                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                                    objects.obj33 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_img_set_src(obj, &img_thermometer_half_40x40);
                                                    lv_img_set_zoom(obj, 120);
                                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_img_recolor(
                                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                                }
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj34 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_text_color(
                                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_label_set_text(obj, "");
                                                }
                                            }
                                        }
                                        {
                                            lv_obj_t *obj = lv_obj_create(parent_obj);
                                            lv_obj_set_pos(obj, -2769, -6077);
                                            lv_obj_set_size(obj, 116, 44);
                                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER,
                                                                             LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER,
                                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER,
                                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                            {
                                                lv_obj_t *parent_obj = obj;
                                                {
                                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                                    objects.obj35 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_img_set_src(obj, &img_clock_40x40);
                                                    lv_img_set_zoom(obj, 120);
                                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_img_recolor(
                                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_text_color(
                                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                                }
                                                {
                                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                                    objects.obj36 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_img_set_src(obj, &img_equality_40x40);
                                                    lv_img_set_zoom(obj, 120);
                                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_img_recolor(
                                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_text_color(
                                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                                }
                                                {
                                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                                    objects.obj37 = obj;
                                                    lv_obj_set_pos(obj, 0, 0);
                                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                                    lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_img_recolor(
                                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_obj_set_style_text_color(
                                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                                    lv_label_set_text(obj, "");
                                                }
                                            }
                                        }
                                    }
                                }
                                {
                                    // profileChart
                                    lv_obj_t *obj = lv_chart_create(parent_obj);
                                    objects.profile_chart = obj;
                                    lv_obj_set_pos(obj, 0, 20);
                                    lv_obj_set_size(obj, 260, 199);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_line_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_line_opa(obj, 100, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_line_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_opa(obj, 150, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_btn_create(parent_obj);
                            objects.obj38 = obj;
                            lv_obj_set_pos(obj, 140, -140);
                            lv_obj_set_size(obj, 30, 30);
                            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_obj38, LV_EVENT_ALL, flowState);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj,
                                                          lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj39 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text_static(obj, "x");
                                }
                            }
                        }
                    }
                }
                {
                    // imagePreview
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.image_preview = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 480, 480);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // profilePreview
                            lv_obj_t *obj = lv_img_create(parent_obj);
                            objects.profile_preview = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 300, 300);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 30, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj,
                                                          lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                        }
                        {
                            lv_obj_t *obj = lv_btn_create(parent_obj);
                            objects.obj40 = obj;
                            lv_obj_set_pos(obj, 140, -140);
                            lv_obj_set_size(obj, 30, 30);
                            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_obj40, LV_EVENT_ALL, flowState);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj,
                                                          lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj41 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text_static(obj, "i");
                                }
                            }
                        }
                    }
                }
            }
        }
        {
            // listView
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.list_view = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.obj42 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 330, 300);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_COLUMN, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_left(obj, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_row(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_column(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 300, 80);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_ITEMS | LV_STATE_DEFAULT);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_ITEMS | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 80, 80);
                                    lv_img_set_zoom(obj, 255);
                                    lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 90, 0);
                                    lv_obj_set_size(obj, 180, 80);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj43 = obj;
                                            lv_obj_set_pos(obj, 0, -20);
                                            lv_obj_set_size(obj, 180, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_20,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "Soup Pro Beta");
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj44 = obj;
                                            lv_obj_set_pos(obj, -75, 20);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_thermometer_half_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj45 = obj;
                                            lv_obj_set_pos(obj, 0, 20);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_clock_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj46 = obj;
                                            lv_obj_set_pos(obj, -39, 20);
                                            lv_obj_set_size(obj, 40, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "93°C");
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj47 = obj;
                                            lv_obj_set_pos(obj, 40, 20);
                                            lv_obj_set_size(obj, 40, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "0:35");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_btn_create(parent_obj);
                                    objects.obj48 = obj;
                                    lv_obj_set_pos(obj, 135, 0);
                                    lv_obj_set_size(obj, 30, 30);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "i");
                                        }
                                    }
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 300, 80);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_ITEMS | LV_STATE_DEFAULT);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_ITEMS | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 80, 80);
                                    lv_img_set_zoom(obj, 255);
                                    lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 90, 0);
                                    lv_obj_set_size(obj, 180, 80);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj49 = obj;
                                            lv_obj_set_pos(obj, 0, -20);
                                            lv_obj_set_size(obj, 180, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_20,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "Soup Pro Beta");
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj50 = obj;
                                            lv_obj_set_pos(obj, -75, 20);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_thermometer_half_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj51 = obj;
                                            lv_obj_set_pos(obj, 0, 20);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_clock_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj52 = obj;
                                            lv_obj_set_pos(obj, -39, 20);
                                            lv_obj_set_size(obj, 40, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "93°C");
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj53 = obj;
                                            lv_obj_set_pos(obj, 40, 20);
                                            lv_obj_set_size(obj, 40, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "0:35");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_btn_create(parent_obj);
                                    objects.obj54 = obj;
                                    lv_obj_set_pos(obj, 135, 0);
                                    lv_obj_set_size(obj, 30, 30);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "i");
                                        }
                                    }
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 300, 80);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_ITEMS | LV_STATE_DEFAULT);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_ITEMS | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 80, 80);
                                    lv_img_set_zoom(obj, 255);
                                    lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 90, 0);
                                    lv_obj_set_size(obj, 180, 80);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj55 = obj;
                                            lv_obj_set_pos(obj, 0, -20);
                                            lv_obj_set_size(obj, 180, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_20,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "Soup Pro Beta");
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj56 = obj;
                                            lv_obj_set_pos(obj, -75, 20);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_thermometer_half_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj57 = obj;
                                            lv_obj_set_pos(obj, 0, 20);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_clock_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj58 = obj;
                                            lv_obj_set_pos(obj, -39, 20);
                                            lv_obj_set_size(obj, 40, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "93°C");
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj59 = obj;
                                            lv_obj_set_pos(obj, 40, 20);
                                            lv_obj_set_size(obj, 40, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "0:35");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_btn_create(parent_obj);
                                    objects.obj60 = obj;
                                    lv_obj_set_pos(obj, 135, 0);
                                    lv_obj_set_size(obj, 30, 30);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "i");
                                        }
                                    }
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 300, 80);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_ITEMS | LV_STATE_DEFAULT);
                            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_ITEMS | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 80, 80);
                                    lv_img_set_zoom(obj, 255);
                                    lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    lv_obj_set_pos(obj, 90, 0);
                                    lv_obj_set_size(obj, 180, 80);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj61 = obj;
                                            lv_obj_set_pos(obj, 0, -20);
                                            lv_obj_set_size(obj, 180, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_20,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "Soup Pro Beta");
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj62 = obj;
                                            lv_obj_set_pos(obj, -75, 20);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_thermometer_half_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_img_create(parent_obj);
                                            objects.obj63 = obj;
                                            lv_obj_set_pos(obj, 0, 20);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_img_set_src(obj, &img_clock_40x40);
                                            lv_img_set_zoom(obj, 120);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj64 = obj;
                                            lv_obj_set_pos(obj, -39, 20);
                                            lv_obj_set_size(obj, 40, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "93°C");
                                        }
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            objects.obj65 = obj;
                                            lv_obj_set_pos(obj, 40, 20);
                                            lv_obj_set_size(obj, 40, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_color(
                                                obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16,
                                                                       LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "0:35");
                                        }
                                    }
                                }
                                {
                                    lv_obj_t *obj = lv_btn_create(parent_obj);
                                    objects.obj66 = obj;
                                    lv_obj_set_pos(obj, 135, 0);
                                    lv_obj_set_size(obj, 30, 30);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 15, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    {
                                        lv_obj_t *parent_obj = obj;
                                        {
                                            lv_obj_t *obj = lv_label_create(parent_obj);
                                            lv_obj_set_pos(obj, 0, 0);
                                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                            lv_label_set_text_static(obj, "i");
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        {
            // gridView
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.grid_view = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // profileGrid
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.profile_grid = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, 312, 312);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // profileTile0
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.profile_tile0 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 150, 150);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_profile_tile0, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj,
                                                          lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_post(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                                          LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_border_width(obj, 3, LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                          LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_opa(obj, 64, LV_PART_MAIN | LV_STATE_DISABLED);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // profileTileImage0
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.profile_tile_image0 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 150, 150);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj67 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 150, 34);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_left(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj68 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 130, 30);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                            }
                        }
                        {
                            // profileTile1
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.profile_tile1 = obj;
                            lv_obj_set_pos(obj, 162, 0);
                            lv_obj_set_size(obj, 150, 150);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_profile_tile1, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj,
                                                          lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_post(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                                          LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_border_width(obj, 3, LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                          LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_opa(obj, 64, LV_PART_MAIN | LV_STATE_DISABLED);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // profileTileImage1
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.profile_tile_image1 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 150, 150);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj69 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 150, 34);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_left(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj70 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 130, 30);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                            }
                        }
                        {
                            // profileTile2
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.profile_tile2 = obj;
                            lv_obj_set_pos(obj, 0, 162);
                            lv_obj_set_size(obj, 150, 150);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_profile_tile2, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj,
                                                          lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_post(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                                          LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_border_width(obj, 3, LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                          LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_opa(obj, 64, LV_PART_MAIN | LV_STATE_DISABLED);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // profileTileImage2
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.profile_tile_image2 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 150, 150);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj71 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 150, 34);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_left(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj72 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 130, 30);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                            }
                        }
                        {
                            // profileTile3
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.profile_tile3 = obj;
                            lv_obj_set_pos(obj, 162, 162);
                            lv_obj_set_size(obj, 150, 150);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_profile_tile3, LV_EVENT_ALL, flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj,
                                                          lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                          LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_post(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                                          LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_border_width(obj, 3, LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                          LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN | LV_STATE_DISABLED);
                            lv_obj_set_style_border_opa(obj, 64, LV_PART_MAIN | LV_STATE_DISABLED);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    // profileTileImage3
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.profile_tile_image3 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 150, 150);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_radius(obj, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_clip_corner(obj, true, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj73 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 150, 34);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_BOTTOM_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 180, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_left(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj74 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 130, 30);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_label_set_text(obj, "");
                                }
                            }
                        }
                    }
                }
                {
                    // profilePageDots
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.profile_page_dots = obj;
                    lv_obj_set_pos(obj, 0, 172);
                    lv_obj_set_size(obj, 480, 10);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_column(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj75 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 10, 10);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 90, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj76 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 10, 10);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj77 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 10, 10);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 90, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj78 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 10, 10);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj79 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 10, 10);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 90, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj80 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 10, 10);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj81 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 10, 10);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 90, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj82 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 10, 10);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj83 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 10, 10);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 90, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj84 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 10, 10);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj85 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 10, 10);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 90, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj86 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 10, 10);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj87 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 10, 10);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 90, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj88 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 10, 10);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                        {
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.obj89 = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, 10, 10);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                                      LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 90, LV_PART_MAIN | LV_STATE_DEFAULT);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_obj_create(parent_obj);
                                    objects.obj90 = obj;
                                    lv_obj_set_pos(obj, 0, 0);
                                    lv_obj_set_size(obj, 10, 10);
                                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_color(obj,
                                                              lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                        }
                    }
                }
            }
        }
        {
            // profileLayoutMenuButton
            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
            objects.profile_layout_menu_button = obj;
            lv_obj_set_pos(obj, 0, -212);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, 32);
            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_menu_dots, NULL);
            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_profile_layout_menu_button, LV_EVENT_ALL, flowState);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][3]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // selectProfile_1
            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
            objects.select_profile_1 = obj;
            lv_obj_set_pos(obj, 0, 190);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_check_40x40, NULL);
            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_select_profile_1, LV_EVENT_ALL, flowState);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                                       LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // closeProfileSelector
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.close_profile_selector = obj;
            lv_obj_set_pos(obj, 0, 210);
            lv_obj_set_size(obj, 40, 40);
            lv_img_set_src(obj, &img_angle_up_40x40);
            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_close_profile_selector, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // previousProfile_1
            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
            objects.previous_profile_1 = obj;
            lv_obj_set_pos(obj, 20, 0);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_angle_left_40x40, NULL);
            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_previous_profile_1, LV_EVENT_ALL, flowState);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                                       LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
            lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_opa(obj, 125, LV_PART_MAIN | LV_STATE_DISABLED);
        }
        {
            // nextProfile_1
            lv_obj_t *obj = lv_imgbtn_create(parent_obj);
            objects.next_profile_1 = obj;
            lv_obj_set_pos(obj, -20, 0);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, 64);
            lv_imgbtn_set_src(obj, LV_IMGBTN_STATE_RELEASED, NULL, &img_angle_right_40x40, NULL);
            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_next_profile_1, LV_EVENT_ALL, flowState);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER |
                                       LV_OBJ_FLAG_SCROLL_ELASTIC | LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_WITH_ARROW);
            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_opa(obj, 125, LV_PART_MAIN | LV_STATE_DISABLED);
        }
        {
            // profileLayoutMenu
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.profile_layout_menu = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 480, 480);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_profile_layout_menu, LV_EVENT_ALL, flowState);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 150, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // profileLayoutMenuCard
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.profile_layout_menu_card = obj;
                    lv_obj_set_pos(obj, 0, -128);
                    lv_obj_set_size(obj, 200, 112);
                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_SCROLLABLE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][9]),
                                              LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][10]),
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // profileLayoutMenuSingle
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.profile_layout_menu_single = obj;
                            lv_obj_set_pos(obj, 0, -26);
                            lv_obj_set_size(obj, 188, 48);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_profile_layout_menu_single, LV_EVENT_ALL,
                                                flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                                      LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_bg_opa(obj, 40, LV_PART_MAIN | LV_STATE_CHECKED);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.obj91 = obj;
                                    lv_obj_set_pos(obj, 14, 0);
                                    lv_obj_set_size(obj, 32, 32);
                                    lv_img_set_src(obj, &img_single);
                                    lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_obj91, LV_EVENT_ALL, flowState);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                        LV_PART_MAIN | LV_STATE_CHECKED);
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj92 = obj;
                                    lv_obj_set_pos(obj, 60, 0);
                                    lv_obj_set_size(obj, 120, 30);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_obj92, LV_EVENT_ALL, flowState);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                        LV_PART_MAIN | LV_STATE_CHECKED);
                                    lv_label_set_text(obj, "Single");
                                }
                            }
                        }
                        {
                            // profileLayoutMenuGrid
                            lv_obj_t *obj = lv_obj_create(parent_obj);
                            objects.profile_layout_menu_grid = obj;
                            lv_obj_set_pos(obj, 0, 26);
                            lv_obj_set_size(obj, 188, 48);
                            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_profile_layout_menu_grid, LV_EVENT_ALL,
                                                flowState);
                            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_radius(obj, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                                      LV_PART_MAIN | LV_STATE_CHECKED);
                            lv_obj_set_style_bg_opa(obj, 40, LV_PART_MAIN | LV_STATE_CHECKED);
                            {
                                lv_obj_t *parent_obj = obj;
                                {
                                    lv_obj_t *obj = lv_img_create(parent_obj);
                                    objects.obj93 = obj;
                                    lv_obj_set_pos(obj, 14, 0);
                                    lv_obj_set_size(obj, 32, 32);
                                    lv_img_set_src(obj, &img_grid);
                                    lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_obj93, LV_EVENT_ALL, flowState);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_img_recolor(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                        LV_PART_MAIN | LV_STATE_CHECKED);
                                }
                                {
                                    lv_obj_t *obj = lv_label_create(parent_obj);
                                    objects.obj94 = obj;
                                    lv_obj_set_pos(obj, 60, 0);
                                    lv_obj_set_size(obj, 120, 30);
                                    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
                                    lv_obj_add_event_cb(obj, event_handler_cb_new_profile_screen_obj94, LV_EVENT_ALL, flowState);
                                    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
                                    lv_obj_set_style_align(obj, LV_ALIGN_LEFT_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(obj, &ui_font_montserrat_24_accented,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_color(
                                        obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                        LV_PART_MAIN | LV_STATE_CHECKED);
                                    lv_label_set_text(obj, "Grid");
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    tick_screen_new_profile_screen();
}

void delete_screen_new_profile_screen() {
    lv_obj_del(objects.new_profile_screen);
    objects.new_profile_screen = 0;
    objects.profile_dials_1 = 0;
    objects.single_view = 0;
    objects.obj25 = 0;
    objects.profile_details = 0;
    objects.simple_preview = 0;
    objects.obj26 = 0;
    objects.obj27 = 0;
    objects.obj28 = 0;
    objects.obj29 = 0;
    objects.obj30 = 0;
    objects.obj31 = 0;
    objects.obj32 = 0;
    objects.chart_preview = 0;
    objects.profile_temp_time_1 = 0;
    objects.obj33 = 0;
    objects.obj34 = 0;
    objects.obj35 = 0;
    objects.obj36 = 0;
    objects.obj37 = 0;
    objects.profile_chart = 0;
    objects.obj38 = 0;
    objects.obj39 = 0;
    objects.image_preview = 0;
    objects.profile_preview = 0;
    objects.obj40 = 0;
    objects.obj41 = 0;
    objects.list_view = 0;
    objects.obj42 = 0;
    objects.obj43 = 0;
    objects.obj44 = 0;
    objects.obj45 = 0;
    objects.obj46 = 0;
    objects.obj47 = 0;
    objects.obj48 = 0;
    objects.obj49 = 0;
    objects.obj50 = 0;
    objects.obj51 = 0;
    objects.obj52 = 0;
    objects.obj53 = 0;
    objects.obj54 = 0;
    objects.obj55 = 0;
    objects.obj56 = 0;
    objects.obj57 = 0;
    objects.obj58 = 0;
    objects.obj59 = 0;
    objects.obj60 = 0;
    objects.obj61 = 0;
    objects.obj62 = 0;
    objects.obj63 = 0;
    objects.obj64 = 0;
    objects.obj65 = 0;
    objects.obj66 = 0;
    objects.grid_view = 0;
    objects.profile_grid = 0;
    objects.profile_tile0 = 0;
    objects.profile_tile_image0 = 0;
    objects.obj67 = 0;
    objects.obj68 = 0;
    objects.profile_tile1 = 0;
    objects.profile_tile_image1 = 0;
    objects.obj69 = 0;
    objects.obj70 = 0;
    objects.profile_tile2 = 0;
    objects.profile_tile_image2 = 0;
    objects.obj71 = 0;
    objects.obj72 = 0;
    objects.profile_tile3 = 0;
    objects.profile_tile_image3 = 0;
    objects.obj73 = 0;
    objects.obj74 = 0;
    objects.profile_page_dots = 0;
    objects.obj75 = 0;
    objects.obj76 = 0;
    objects.obj77 = 0;
    objects.obj78 = 0;
    objects.obj79 = 0;
    objects.obj80 = 0;
    objects.obj81 = 0;
    objects.obj82 = 0;
    objects.obj83 = 0;
    objects.obj84 = 0;
    objects.obj85 = 0;
    objects.obj86 = 0;
    objects.obj87 = 0;
    objects.obj88 = 0;
    objects.obj89 = 0;
    objects.obj90 = 0;
    objects.profile_layout_menu_button = 0;
    objects.select_profile_1 = 0;
    objects.close_profile_selector = 0;
    objects.previous_profile_1 = 0;
    objects.next_profile_1 = 0;
    objects.profile_layout_menu = 0;
    objects.profile_layout_menu_card = 0;
    objects.profile_layout_menu_single = 0;
    objects.obj91 = 0;
    objects.obj92 = 0;
    objects.profile_layout_menu_grid = 0;
    objects.obj93 = 0;
    objects.obj94 = 0;
    screen_new_profile_screen_state.profile_dials_1.scale = 0;
    screen_new_profile_screen_state.profile_dials_1.indicator = 0;
    screen_new_profile_screen_state.profile_dials_1.indicator1 = 0;
    screen_new_profile_screen_state.profile_dials_1.indicator2 = 0;
    screen_new_profile_screen_state.profile_dials_1.scale1 = 0;
    screen_new_profile_screen_state.profile_dials_1.indicator3 = 0;
    screen_new_profile_screen_state.profile_dials_1.indicator4 = 0;
    screen_new_profile_screen_state.profile_dials_1.indicator5 = 0;
    screen_new_profile_screen_state.profile_dials_1.scale2 = 0;
    screen_new_profile_screen_state.profile_dials_1.indicator6 = 0;
    screen_new_profile_screen_state.profile_dials_1.indicator7 = 0;
    screen_new_profile_screen_state.profile_dials_1.indicator8 = 0;
    deletePageFlowState(8);
}

void tick_screen_new_profile_screen() {
    screen_new_profile_screen_state_t *state = &screen_new_profile_screen_state;
    (void)state;
    void *flowState = getFlowState(0, 8);
    (void)flowState;
    tick_user_widget_dials(getFlowState(flowState, 0), 104, &state->profile_dials_1);
    {
        bool new_val = evalBooleanProperty(flowState, 2, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.single_view, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.single_view;
            if (new_val) {
                lv_obj_add_flag(objects.single_view, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.single_view, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 3, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj25);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj25;
            lv_label_set_text(objects.obj25, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 3, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.obj25, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj25;
            if (new_val) {
                lv_obj_add_state(objects.obj25, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.obj25, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 4, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.profile_details, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_details;
            if (new_val) {
                lv_obj_add_flag(objects.profile_details, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.profile_details, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.simple_preview, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.simple_preview;
            if (new_val) {
                lv_obj_add_flag(objects.simple_preview, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.simple_preview, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 8, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj27);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj27;
            lv_label_set_text(objects.obj27, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 10, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj28, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj28;
            if (new_val) {
                lv_obj_add_flag(objects.obj28, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj28, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 11, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj29, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj29;
            if (new_val) {
                lv_obj_add_flag(objects.obj29, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj29, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 12, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj30);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj30;
            lv_label_set_text(objects.obj30, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 14, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj31);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj31;
            lv_label_set_text(objects.obj31, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 15, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj32);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj32;
            lv_label_set_text(objects.obj32, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 16, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.chart_preview, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.chart_preview;
            if (new_val) {
                lv_obj_add_flag(objects.chart_preview, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.chart_preview, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 20, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj34);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj34;
            lv_label_set_text(objects.obj34, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 22, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj35, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj35;
            if (new_val) {
                lv_obj_add_flag(objects.obj35, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj35, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 23, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj36, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj36;
            if (new_val) {
                lv_obj_add_flag(objects.obj36, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj36, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 24, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj37);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj37;
            lv_label_set_text(objects.obj37, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 26, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj38, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj38;
            if (new_val) {
                lv_obj_add_flag(objects.obj38, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj38, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 28, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.image_preview, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.image_preview;
            if (new_val) {
                lv_obj_add_flag(objects.image_preview, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.image_preview, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 29, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.profile_preview, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_preview;
            if (new_val) {
                lv_obj_add_flag(objects.profile_preview, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.profile_preview, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 74, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.grid_view, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.grid_view;
            if (new_val) {
                lv_obj_add_flag(objects.grid_view, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.grid_view, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 76, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.profile_tile0, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile0;
            if (new_val) {
                lv_obj_add_state(objects.profile_tile0, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.profile_tile0, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 76, 4, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.profile_tile0, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile0;
            if (new_val) {
                lv_obj_add_state(objects.profile_tile0, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.profile_tile0, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 77, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.profile_tile_image0, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile_image0;
            if (new_val) {
                lv_obj_add_flag(objects.profile_tile_image0, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.profile_tile_image0, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 78, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj67);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj67;
            lv_label_set_text(objects.obj67, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 78, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj67, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj67;
            if (new_val) {
                lv_obj_add_flag(objects.obj67, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj67, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 79, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj68);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj68;
            lv_label_set_text(objects.obj68, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 79, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj68, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj68;
            if (new_val) {
                lv_obj_add_flag(objects.obj68, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj68, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 80, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.profile_tile1, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile1;
            if (new_val) {
                lv_obj_add_state(objects.profile_tile1, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.profile_tile1, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 80, 4, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.profile_tile1, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile1;
            if (new_val) {
                lv_obj_add_state(objects.profile_tile1, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.profile_tile1, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 81, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.profile_tile_image1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile_image1;
            if (new_val) {
                lv_obj_add_flag(objects.profile_tile_image1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.profile_tile_image1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 82, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj69);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj69;
            lv_label_set_text(objects.obj69, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 82, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj69, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj69;
            if (new_val) {
                lv_obj_add_flag(objects.obj69, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj69, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 83, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj70);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj70;
            lv_label_set_text(objects.obj70, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 83, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj70, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj70;
            if (new_val) {
                lv_obj_add_flag(objects.obj70, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj70, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 84, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.profile_tile2, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile2;
            if (new_val) {
                lv_obj_add_state(objects.profile_tile2, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.profile_tile2, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 84, 4, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.profile_tile2, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile2;
            if (new_val) {
                lv_obj_add_state(objects.profile_tile2, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.profile_tile2, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 85, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.profile_tile_image2, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile_image2;
            if (new_val) {
                lv_obj_add_flag(objects.profile_tile_image2, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.profile_tile_image2, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 86, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj71);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj71;
            lv_label_set_text(objects.obj71, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 86, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj71, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj71;
            if (new_val) {
                lv_obj_add_flag(objects.obj71, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj71, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 87, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj72);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj72;
            lv_label_set_text(objects.obj72, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 87, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj72, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj72;
            if (new_val) {
                lv_obj_add_flag(objects.obj72, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj72, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 88, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.profile_tile3, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile3;
            if (new_val) {
                lv_obj_add_state(objects.profile_tile3, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.profile_tile3, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 88, 4, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.profile_tile3, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile3;
            if (new_val) {
                lv_obj_add_state(objects.profile_tile3, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.profile_tile3, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 89, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.profile_tile_image3, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_tile_image3;
            if (new_val) {
                lv_obj_add_flag(objects.profile_tile_image3, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.profile_tile_image3, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 90, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj73);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj73;
            lv_label_set_text(objects.obj73, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 90, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj73, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj73;
            if (new_val) {
                lv_obj_add_flag(objects.obj73, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj73, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 91, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj74);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj74;
            lv_label_set_text(objects.obj74, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 91, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj74, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj74;
            if (new_val) {
                lv_obj_add_flag(objects.obj74, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj74, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 93, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj75, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj75;
            if (new_val) {
                lv_obj_add_flag(objects.obj75, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj75, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 94, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj76, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj76;
            if (new_val) {
                lv_obj_add_flag(objects.obj76, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj76, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 95, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj77, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj77;
            if (new_val) {
                lv_obj_add_flag(objects.obj77, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj77, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 96, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj78, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj78;
            if (new_val) {
                lv_obj_add_flag(objects.obj78, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj78, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 97, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj79, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj79;
            if (new_val) {
                lv_obj_add_flag(objects.obj79, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj79, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 98, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj80, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj80;
            if (new_val) {
                lv_obj_add_flag(objects.obj80, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj80, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 99, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj81, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj81;
            if (new_val) {
                lv_obj_add_flag(objects.obj81, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj81, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 100, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj82, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj82;
            if (new_val) {
                lv_obj_add_flag(objects.obj82, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj82, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 101, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj83, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj83;
            if (new_val) {
                lv_obj_add_flag(objects.obj83, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj83, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 102, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj84, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj84;
            if (new_val) {
                lv_obj_add_flag(objects.obj84, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj84, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 103, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj85, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj85;
            if (new_val) {
                lv_obj_add_flag(objects.obj85, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj85, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 104, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj86, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj86;
            if (new_val) {
                lv_obj_add_flag(objects.obj86, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj86, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 105, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj87, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj87;
            if (new_val) {
                lv_obj_add_flag(objects.obj87, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj87, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 106, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj88, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj88;
            if (new_val) {
                lv_obj_add_flag(objects.obj88, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj88, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 107, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj89, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj89;
            if (new_val) {
                lv_obj_add_flag(objects.obj89, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj89, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 108, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj90, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj90;
            if (new_val) {
                lv_obj_add_flag(objects.obj90, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj90, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 110, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.select_profile_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.select_profile_1;
            if (new_val) {
                lv_obj_add_flag(objects.select_profile_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.select_profile_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 111, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.close_profile_selector, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.close_profile_selector;
            if (new_val) {
                lv_obj_add_flag(objects.close_profile_selector, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.close_profile_selector, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 112, 3, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.previous_profile_1, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.previous_profile_1;
            if (new_val) {
                lv_obj_add_state(objects.previous_profile_1, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.previous_profile_1, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 113, 3, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(objects.next_profile_1, LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.next_profile_1;
            if (new_val) {
                lv_obj_add_state(objects.next_profile_1, LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(objects.next_profile_1, LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 114, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.profile_layout_menu, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_layout_menu;
            if (new_val) {
                lv_obj_add_flag(objects.profile_layout_menu, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.profile_layout_menu, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 116, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.profile_layout_menu_single, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_layout_menu_single;
            if (new_val) {
                lv_obj_add_state(objects.profile_layout_menu_single, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.profile_layout_menu_single, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 117, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.obj91, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj91;
            if (new_val) {
                lv_obj_add_state(objects.obj91, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.obj91, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 118, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.obj92, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj92;
            if (new_val) {
                lv_obj_add_state(objects.obj92, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.obj92, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 119, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.profile_layout_menu_grid, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.profile_layout_menu_grid;
            if (new_val) {
                lv_obj_add_state(objects.profile_layout_menu_grid, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.profile_layout_menu_grid, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 120, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.obj93, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj93;
            if (new_val) {
                lv_obj_add_state(objects.obj93, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.obj93, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 121, 3, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(objects.obj94, LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj94;
            if (new_val) {
                lv_obj_add_state(objects.obj94, LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(objects.obj94, LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_welcome_screen() {
    void *flowState = getFlowState(0, 9);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.welcome_screen = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.obj95 = obj;
            lv_obj_set_pos(obj, 0, -140);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Welcome to");
        }
        {
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.obj96 = obj;
            lv_obj_set_pos(obj, 0, -80);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_logo);
            lv_img_set_zoom(obj, 255);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // welcomeIcon
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.welcome_icon = obj;
            lv_obj_set_pos(obj, 0, 210);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_angle_right_40x40);
            lv_img_set_zoom(obj, 255);
            lv_obj_add_event_cb(obj, event_handler_cb_welcome_screen_welcome_icon, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // standbyIcons_2
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.standby_icons_2 = obj;
            lv_obj_set_pos(obj, 0, -210);
            lv_obj_set_size(obj, 300, 20);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_cross_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // wifiIcon_2
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.wifi_icon_2 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_wifi_20x20);
                    lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // bluetoothIcon_2
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.bluetooth_icon_2 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_bluetooth_alt_20x20);
                    lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // updateIcon_2
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    objects.update_icon_2 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_refresh_20x20);
                    lv_obj_set_style_border_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                                  LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
        {
            // status_1
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.status_1 = obj;
            lv_obj_set_pos(obj, 0, 150);
            lv_obj_set_size(obj, 250, LV_SIZE_CONTENT);
            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_20, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // qrcodeWelcome
            lv_obj_t *obj = lv_qrcode_create(parent_obj, 128, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][1]),
                                             lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]));
            objects.qrcode_welcome = obj;
            lv_obj_set_pos(obj, 0, 110);
            lv_obj_set_size(obj, 130, 128);
            lv_qrcode_update(obj, "WIFI:S:GaggiMate;;;;", 20);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.obj97 = obj;
            lv_obj_set_pos(obj, 0, -10);
            lv_obj_set_size(obj, 400, LV_SIZE_CONTENT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Scan the QR Code to start setting up your machine");
        }
    }

    tick_screen_welcome_screen();
}

void delete_screen_welcome_screen() {
    lv_obj_del(objects.welcome_screen);
    objects.welcome_screen = 0;
    objects.obj95 = 0;
    objects.obj96 = 0;
    objects.welcome_icon = 0;
    objects.standby_icons_2 = 0;
    objects.wifi_icon_2 = 0;
    objects.bluetooth_icon_2 = 0;
    objects.update_icon_2 = 0;
    objects.status_1 = 0;
    objects.qrcode_welcome = 0;
    objects.obj97 = 0;
    deletePageFlowState(9);
}

void tick_screen_welcome_screen() {
    void *flowState = getFlowState(0, 9);
    (void)flowState;
    {
        bool new_val = evalBooleanProperty(flowState, 0, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj95, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj95;
            if (new_val) {
                lv_obj_add_flag(objects.obj95, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj95, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 3, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.welcome_icon, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.welcome_icon;
            if (new_val) {
                lv_obj_add_flag(objects.welcome_icon, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.welcome_icon, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.wifi_icon_2, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.wifi_icon_2;
            if (new_val) {
                lv_obj_add_flag(objects.wifi_icon_2, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.wifi_icon_2, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.bluetooth_icon_2, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.bluetooth_icon_2;
            if (new_val) {
                lv_obj_add_flag(objects.bluetooth_icon_2, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.bluetooth_icon_2, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 7, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.update_icon_2, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.update_icon_2;
            if (new_val) {
                lv_obj_add_flag(objects.update_icon_2, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.update_icon_2, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 8, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.status_1);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.status_1;
            lv_label_set_text(objects.status_1, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 8, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.status_1, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.status_1;
            if (new_val) {
                lv_obj_add_flag(objects.status_1, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.status_1, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 9, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.qrcode_welcome, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.qrcode_welcome;
            if (new_val) {
                lv_obj_add_flag(objects.qrcode_welcome, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.qrcode_welcome, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 10, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(objects.obj97, LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.obj97;
            if (new_val) {
                lv_obj_add_flag(objects.obj97, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(objects.obj97, LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
}

void create_user_widget_dials(lv_obj_t *parent_obj, void *flowState, int startWidgetIndex, user_widget_dials_state_t *state) {
    (void)flowState;
    (void)startWidgetIndex;
    (void)state;
    lv_obj_t *obj = parent_obj;
    {
        lv_obj_t *parent_obj = obj;
        {
            // tempGauge
            lv_obj_t *obj = lv_meter_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 0] = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 500, 500);
            {
                lv_meter_scale_t *scale = lv_meter_add_scale(obj);
                state->scale = scale;
                lv_meter_set_scale_ticks(obj, scale, 25, 10, 25,
                                         lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][5]));
                lv_meter_set_scale_major_ticks(obj, scale, 0, 0, 0, lv_color_hex(0x000000), 0);
                lv_meter_set_scale_range(obj, scale, 0, 160, 120, 120);
                {
                    state->indicator = lv_meter_add_needle_img(obj, scale, &img_indicator_small, -233, 0);
                }
                {
                    state->indicator1 = lv_meter_add_needle_img(obj, scale, &img_indicator_small_inside, -195, 0);
                }
                {
                    lv_meter_indicator_t *indicator =
                        lv_meter_add_scale_lines(obj, scale, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]), false, 0);
                    state->indicator2 = indicator;
                    lv_meter_set_indicator_start_value(obj, indicator, 0);
                }
            }
            lv_obj_add_event_cb(obj, event_handler_cb_dials_temp_gauge, LV_EVENT_ALL, flowState);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
            lv_obj_set_scroll_dir(obj, LV_DIR_NONE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_opa(obj, 0, LV_PART_INDICATOR | LV_STATE_DEFAULT);
        }
        {
            // tempGaugeFull
            lv_obj_t *obj = lv_meter_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 1] = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 500, 500);
            {
                lv_meter_scale_t *scale = lv_meter_add_scale(obj);
                state->scale1 = scale;
                lv_meter_set_scale_ticks(obj, scale, 62, 10, 25,
                                         lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][5]));
                lv_meter_set_scale_major_ticks(obj, scale, 0, 0, 0, lv_color_hex(0x000000), 0);
                lv_meter_set_scale_range(obj, scale, 0, 160, 300, 120);
                {
                    state->indicator3 = lv_meter_add_needle_img(obj, scale, &img_indicator_small, -233, 0);
                }
                {
                    state->indicator4 = lv_meter_add_needle_img(obj, scale, &img_indicator_small_inside, -195, 0);
                }
                {
                    lv_meter_indicator_t *indicator =
                        lv_meter_add_scale_lines(obj, scale, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]), false, 0);
                    state->indicator5 = indicator;
                    lv_meter_set_indicator_start_value(obj, indicator, 0);
                }
            }
            lv_obj_add_event_cb(obj, event_handler_cb_dials_temp_gauge_full, LV_EVENT_ALL, flowState);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_opa(obj, 0, LV_PART_INDICATOR | LV_STATE_DEFAULT);
        }
        {
            // pressureGauge
            lv_obj_t *obj = lv_meter_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 2] = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 500, 500);
            {
                lv_meter_scale_t *scale = lv_meter_add_scale(obj);
                state->scale2 = scale;
                lv_meter_set_scale_ticks(obj, scale, 25, 10, 25,
                                         lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][5]));
                lv_meter_set_scale_major_ticks(obj, scale, 0, 0, 0, lv_color_hex(0x000000), 0);
                lv_meter_set_scale_range(obj, scale, 160, 0, 120, 300);
                {
                    state->indicator6 = lv_meter_add_needle_img(obj, scale, &img_indicator_small, -233, 0);
                }
                {
                    state->indicator7 = lv_meter_add_needle_img(obj, scale, &img_indicator_small_inside, -195, 0);
                }
                {
                    lv_meter_indicator_t *indicator =
                        lv_meter_add_scale_lines(obj, scale, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                                 lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]), false, 0);
                    state->indicator8 = indicator;
                    lv_meter_set_indicator_start_value(obj, indicator, 0);
                }
            }
            lv_obj_add_event_cb(obj, event_handler_cb_dials_pressure_gauge, LV_EVENT_ALL, flowState);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
            lv_obj_set_scroll_dir(obj, LV_DIR_NONE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_opa(obj, 0, LV_PART_INDICATOR | LV_STATE_DEFAULT);
        }
        {
            // standbyIcon
            lv_obj_t *obj = lv_img_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 3] = obj;
            lv_obj_set_pos(obj, 0, 210);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_power_40x40);
            lv_obj_add_event_cb(obj, event_handler_cb_dials_standby_icon, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // menuIcon
            lv_obj_t *obj = lv_img_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 4] = obj;
            lv_obj_set_pos(obj, 0, 210);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_angle_up_40x40);
            lv_obj_add_event_cb(obj, event_handler_cb_dials_menu_icon, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // tempIcon
            lv_obj_t *obj = lv_img_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 5] = obj;
            lv_obj_set_pos(obj, -85, 200);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_thermometer_half_40x40);
            lv_img_set_zoom(obj, 150);
            lv_obj_add_event_cb(obj, event_handler_cb_dials_temp_icon, LV_EVENT_ALL, flowState);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][2]),
                                         LV_PART_MAIN | LV_STATE_CHECKED);
            lv_obj_set_style_img_opa(obj, 125, LV_PART_MAIN | LV_STATE_DISABLED);
        }
        {
            // pressureIcon
            lv_obj_t *obj = lv_img_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 6] = obj;
            lv_obj_set_pos(obj, 85, 200);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_tachometer_fast_40x40);
            lv_img_set_zoom(obj, 150);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][7]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // pressureText
            lv_obj_t *obj = lv_label_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 7] = obj;
            lv_obj_set_pos(obj, 50, -205);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // tempText
            lv_obj_t *obj = lv_label_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 8] = obj;
            lv_obj_set_pos(obj, -50, -205);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // tempTextFull
            lv_obj_t *obj = lv_label_create(parent_obj);
            ((lv_obj_t **)&objects)[startWidgetIndex + 9] = obj;
            lv_obj_set_pos(obj, 70, 205);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
    }
}

void tick_user_widget_dials(void *flowState, int startWidgetIndex, user_widget_dials_state_t *state) {
    (void)flowState;
    (void)startWidgetIndex;
    (void)state;
    {
        if (state->indicator) {
            int32_t new_val = evalIntegerProperty(flowState, 1, 4, "Failed to evaluate Value in Meter widget");
            int32_t cur_val = state->indicator->start_value;
            if (new_val != cur_val) {
                tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 0];
                lv_meter_set_indicator_value(((lv_obj_t **)&objects)[startWidgetIndex + 0], state->indicator, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        if (state->indicator1) {
            int32_t new_val = evalIntegerProperty(flowState, 1, 5, "Failed to evaluate Value in Meter widget");
            int32_t cur_val = state->indicator1->start_value;
            if (new_val != cur_val) {
                tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 0];
                lv_meter_set_indicator_value(((lv_obj_t **)&objects)[startWidgetIndex + 0], state->indicator1, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        if (state->indicator2) {
            int32_t new_val = evalIntegerProperty(flowState, 1, 6, "Failed to evaluate End value in Meter widget");
            int32_t cur_val = state->indicator2->end_value;
            if (new_val != cur_val) {
                tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 0];
                lv_meter_set_indicator_end_value(((lv_obj_t **)&objects)[startWidgetIndex + 0], state->indicator2, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 1, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 0], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 0];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 0], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 0], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        if (state->indicator3) {
            int32_t new_val = evalIntegerProperty(flowState, 0, 4, "Failed to evaluate Value in Meter widget");
            int32_t cur_val = state->indicator3->start_value;
            if (new_val != cur_val) {
                tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 1];
                lv_meter_set_indicator_value(((lv_obj_t **)&objects)[startWidgetIndex + 1], state->indicator3, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        if (state->indicator4) {
            int32_t new_val = evalIntegerProperty(flowState, 0, 5, "Failed to evaluate Value in Meter widget");
            int32_t cur_val = state->indicator4->start_value;
            if (new_val != cur_val) {
                tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 1];
                lv_meter_set_indicator_value(((lv_obj_t **)&objects)[startWidgetIndex + 1], state->indicator4, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        if (state->indicator5) {
            int32_t new_val = evalIntegerProperty(flowState, 0, 6, "Failed to evaluate End value in Meter widget");
            int32_t cur_val = state->indicator5->end_value;
            if (new_val != cur_val) {
                tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 1];
                lv_meter_set_indicator_end_value(((lv_obj_t **)&objects)[startWidgetIndex + 1], state->indicator5, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 0, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 1], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 1];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 1], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 1], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        if (state->indicator6) {
            int32_t new_val = evalIntegerProperty(flowState, 2, 4, "Failed to evaluate Value in Meter widget");
            int32_t cur_val = state->indicator6->start_value;
            if (new_val != cur_val) {
                tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 2];
                lv_meter_set_indicator_value(((lv_obj_t **)&objects)[startWidgetIndex + 2], state->indicator6, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        if (state->indicator7) {
            int32_t new_val = evalIntegerProperty(flowState, 2, 5, "Failed to evaluate Value in Meter widget");
            int32_t cur_val = state->indicator7->start_value;
            if (new_val != cur_val) {
                tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 2];
                lv_meter_set_indicator_value(((lv_obj_t **)&objects)[startWidgetIndex + 2], state->indicator7, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        if (state->indicator8) {
            int32_t new_val = evalIntegerProperty(flowState, 2, 6, "Failed to evaluate End value in Meter widget");
            int32_t cur_val = state->indicator8->end_value;
            if (new_val != cur_val) {
                tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 2];
                lv_meter_set_indicator_end_value(((lv_obj_t **)&objects)[startWidgetIndex + 2], state->indicator8, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 2, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 2], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 2];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 2], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 2], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 3, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 3], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 3];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 3], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 3], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 4, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 4], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 4];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 4], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 4], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 5];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 5];
            if (new_val) {
                lv_obj_add_state(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 5, "Failed to evaluate Disabled state");
        bool cur_val = lv_obj_has_state(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_STATE_DISABLED);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 5];
            if (new_val) {
                lv_obj_add_state(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_STATE_DISABLED);
            } else {
                lv_obj_clear_state(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_STATE_DISABLED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 6], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 6];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 6], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 6], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 7, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(((lv_obj_t **)&objects)[startWidgetIndex + 7]);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 7];
            lv_label_set_text(((lv_obj_t **)&objects)[startWidgetIndex + 7], new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 7, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 7], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 7];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 7], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 7], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 8, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(((lv_obj_t **)&objects)[startWidgetIndex + 8]);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 8];
            lv_label_set_text(((lv_obj_t **)&objects)[startWidgetIndex + 8], new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 8, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 8], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 8];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 8], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 8], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 9, 4, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(((lv_obj_t **)&objects)[startWidgetIndex + 9]);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 9];
            lv_label_set_text(((lv_obj_t **)&objects)[startWidgetIndex + 9], new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 9, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 9], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 9];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 9], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 9], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
}

void create_user_widget_warnings(lv_obj_t *parent_obj, void *flowState, int startWidgetIndex) {
    (void)flowState;
    (void)startWidgetIndex;
    lv_obj_t *obj = parent_obj;
    {
        lv_obj_t *parent_obj = obj;
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 220, 30);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_layout(obj, LV_LAYOUT_FLEX, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_flow(obj, LV_FLEX_FLOW_ROW, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_main_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_flex_track_place(obj, LV_FLEX_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // steamSwitchOn
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    ((lv_obj_t **)&objects)[startWidgetIndex + 0] = obj;
                    lv_obj_set_pos(obj, 12, 5);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_light_switch_off_20x20);
                    lv_obj_add_event_cb(obj, event_handler_cb_warnings_steam_switch_on, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][8]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 LV_PART_MAIN | LV_STATE_CHECKED);
                }
                {
                    // scaleLost
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    ((lv_obj_t **)&objects)[startWidgetIndex + 1] = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_link_slash_alt_20x20);
                    lv_obj_add_event_cb(obj, event_handler_cb_warnings_scale_lost, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][8]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 LV_PART_MAIN | LV_STATE_CHECKED);
                }
                {
                    // scaleBattery
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    ((lv_obj_t **)&objects)[startWidgetIndex + 2] = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_battery_exclamation_20x20);
                    lv_obj_add_event_cb(obj, event_handler_cb_warnings_scale_battery, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][8]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 LV_PART_MAIN | LV_STATE_CHECKED);
                }
                {
                    // flushReminder
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    ((lv_obj_t **)&objects)[startWidgetIndex + 3] = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_raindrops_filled_20x20);
                    lv_obj_add_event_cb(obj, event_handler_cb_warnings_flush_reminder, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][8]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 LV_PART_MAIN | LV_STATE_CHECKED);
                }
                {
                    // waterLow
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    ((lv_obj_t **)&objects)[startWidgetIndex + 4] = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_tint_slash_20x20);
                    lv_obj_add_event_cb(obj, event_handler_cb_warnings_water_low, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][8]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 LV_PART_MAIN | LV_STATE_CHECKED);
                }
                {
                    // tempUnstable
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    ((lv_obj_t **)&objects)[startWidgetIndex + 5] = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_high_temperature_alert_20x20);
                    lv_obj_add_event_cb(obj, event_handler_cb_warnings_temp_unstable, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][8]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 LV_PART_MAIN | LV_STATE_CHECKED);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_CHECKED);
                }
                {
                    // cleanPending
                    lv_obj_t *obj = lv_img_create(parent_obj);
                    ((lv_obj_t **)&objects)[startWidgetIndex + 6] = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_img_set_src(obj, &img_broom);
                    lv_obj_add_event_cb(obj, event_handler_cb_warnings_clean_pending, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][8]),
                                                 LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_img_recolor(obj, lv_color_hex(theme_colors[eez_flow_get_selected_theme_index()][6]),
                                                 LV_PART_MAIN | LV_STATE_CHECKED);
                    lv_obj_set_style_img_recolor_opa(obj, 255, LV_PART_MAIN | LV_STATE_CHECKED);
                }
            }
        }
    }
}

void tick_user_widget_warnings(void *flowState, int startWidgetIndex) {
    (void)flowState;
    (void)startWidgetIndex;
    {
        bool new_val = evalBooleanProperty(flowState, 0, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 0], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 0];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 0], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 0], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 0, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(((lv_obj_t **)&objects)[startWidgetIndex + 0], LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 0];
            if (new_val) {
                lv_obj_add_state(((lv_obj_t **)&objects)[startWidgetIndex + 0], LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(((lv_obj_t **)&objects)[startWidgetIndex + 0], LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 2, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 1], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 1];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 1], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 1], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 2, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(((lv_obj_t **)&objects)[startWidgetIndex + 1], LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 1];
            if (new_val) {
                lv_obj_add_state(((lv_obj_t **)&objects)[startWidgetIndex + 1], LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(((lv_obj_t **)&objects)[startWidgetIndex + 1], LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 3, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 2], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 2];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 2], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 2], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 3, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(((lv_obj_t **)&objects)[startWidgetIndex + 2], LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 2];
            if (new_val) {
                lv_obj_add_state(((lv_obj_t **)&objects)[startWidgetIndex + 2], LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(((lv_obj_t **)&objects)[startWidgetIndex + 2], LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 4, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 3], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 3];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 3], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 3], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 4, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(((lv_obj_t **)&objects)[startWidgetIndex + 3], LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 3];
            if (new_val) {
                lv_obj_add_state(((lv_obj_t **)&objects)[startWidgetIndex + 3], LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(((lv_obj_t **)&objects)[startWidgetIndex + 3], LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 4], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 4];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 4], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 4], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 5, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(((lv_obj_t **)&objects)[startWidgetIndex + 4], LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 4];
            if (new_val) {
                lv_obj_add_state(((lv_obj_t **)&objects)[startWidgetIndex + 4], LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(((lv_obj_t **)&objects)[startWidgetIndex + 4], LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 5];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 6, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 5];
            if (new_val) {
                lv_obj_add_state(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(((lv_obj_t **)&objects)[startWidgetIndex + 5], LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 7, 3, "Failed to evaluate Hidden flag");
        bool cur_val = lv_obj_has_flag(((lv_obj_t **)&objects)[startWidgetIndex + 6], LV_OBJ_FLAG_HIDDEN);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 6];
            if (new_val) {
                lv_obj_add_flag(((lv_obj_t **)&objects)[startWidgetIndex + 6], LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_clear_flag(((lv_obj_t **)&objects)[startWidgetIndex + 6], LV_OBJ_FLAG_HIDDEN);
            }
            tick_value_change_obj = NULL;
        }
    }
    {
        bool new_val = evalBooleanProperty(flowState, 7, 4, "Failed to evaluate Checked state");
        bool cur_val = lv_obj_has_state(((lv_obj_t **)&objects)[startWidgetIndex + 6], LV_STATE_CHECKED);
        if (new_val != cur_val) {
            tick_value_change_obj = ((lv_obj_t **)&objects)[startWidgetIndex + 6];
            if (new_val) {
                lv_obj_add_state(((lv_obj_t **)&objects)[startWidgetIndex + 6], LV_STATE_CHECKED);
            } else {
                lv_obj_clear_state(((lv_obj_t **)&objects)[startWidgetIndex + 6], LV_STATE_CHECKED);
            }
            tick_value_change_obj = NULL;
        }
    }
}

typedef void (*create_screen_func_t)();
create_screen_func_t create_screen_funcs[] = {
    create_screen_standby_screen,     create_screen_brew_screen,    create_screen_status_screen, create_screen_menu_screen_new,
    create_screen_steam_screen,       create_screen_water_screen,   create_screen_grind_screen,  create_screen_info_screen,
    create_screen_new_profile_screen, create_screen_welcome_screen,
};
void create_screen(int screen_index) { create_screen_funcs[screen_index](); }
void create_screen_by_id(enum ScreensEnum screenId) { create_screen_funcs[screenId - 1](); }

typedef void (*delete_screen_func_t)();
delete_screen_func_t delete_screen_funcs[] = {
    delete_screen_standby_screen,     delete_screen_brew_screen,    delete_screen_status_screen, delete_screen_menu_screen_new,
    delete_screen_steam_screen,       delete_screen_water_screen,   delete_screen_grind_screen,  delete_screen_info_screen,
    delete_screen_new_profile_screen, delete_screen_welcome_screen,
};
void delete_screen(int screen_index) { delete_screen_funcs[screen_index](); }
void delete_screen_by_id(enum ScreensEnum screenId) { delete_screen_funcs[screenId - 1](); }

typedef void (*tick_screen_func_t)();
tick_screen_func_t tick_screen_funcs[] = {
    tick_screen_standby_screen,     tick_screen_brew_screen,    tick_screen_status_screen, tick_screen_menu_screen_new,
    tick_screen_steam_screen,       tick_screen_water_screen,   tick_screen_grind_screen,  tick_screen_info_screen,
    tick_screen_new_profile_screen, tick_screen_welcome_screen,
};
void tick_screen(int screen_index) {
    if (screen_index >= 0 && screen_index < 10) {
        tick_screen_funcs[screen_index]();
    }
}
void tick_screen_by_id(enum ScreensEnum screenId) { tick_screen(screenId - 1); }

//
// Styles
//

static const char *style_names[] = {"Text-theme-color", "images-theme-color", "screen-theme-color"};

extern void add_style(lv_obj_t *obj, int32_t styleIndex);
extern void remove_style(lv_obj_t *obj, int32_t styleIndex);

//
// Fonts
//

ext_font_desc_t fonts[] = {
    {"montserrat-symbol", &ui_font_montserrat_symbol}, {"montserrat-24-accented", &ui_font_montserrat_24_accented},
#if LV_FONT_MONTSERRAT_8
    {"MONTSERRAT_8", &lv_font_montserrat_8},
#endif
#if LV_FONT_MONTSERRAT_10
    {"MONTSERRAT_10", &lv_font_montserrat_10},
#endif
#if LV_FONT_MONTSERRAT_12
    {"MONTSERRAT_12", &lv_font_montserrat_12},
#endif
#if LV_FONT_MONTSERRAT_14
    {"MONTSERRAT_14", &lv_font_montserrat_14},
#endif
#if LV_FONT_MONTSERRAT_16
    {"MONTSERRAT_16", &lv_font_montserrat_16},
#endif
#if LV_FONT_MONTSERRAT_18
    {"MONTSERRAT_18", &lv_font_montserrat_18},
#endif
#if LV_FONT_MONTSERRAT_20
    {"MONTSERRAT_20", &lv_font_montserrat_20},
#endif
#if LV_FONT_MONTSERRAT_22
    {"MONTSERRAT_22", &lv_font_montserrat_22},
#endif
#if LV_FONT_MONTSERRAT_24
    {"MONTSERRAT_24", &lv_font_montserrat_24},
#endif
#if LV_FONT_MONTSERRAT_26
    {"MONTSERRAT_26", &lv_font_montserrat_26},
#endif
#if LV_FONT_MONTSERRAT_28
    {"MONTSERRAT_28", &lv_font_montserrat_28},
#endif
#if LV_FONT_MONTSERRAT_30
    {"MONTSERRAT_30", &lv_font_montserrat_30},
#endif
#if LV_FONT_MONTSERRAT_32
    {"MONTSERRAT_32", &lv_font_montserrat_32},
#endif
#if LV_FONT_MONTSERRAT_34
    {"MONTSERRAT_34", &lv_font_montserrat_34},
#endif
#if LV_FONT_MONTSERRAT_36
    {"MONTSERRAT_36", &lv_font_montserrat_36},
#endif
#if LV_FONT_MONTSERRAT_38
    {"MONTSERRAT_38", &lv_font_montserrat_38},
#endif
#if LV_FONT_MONTSERRAT_40
    {"MONTSERRAT_40", &lv_font_montserrat_40},
#endif
#if LV_FONT_MONTSERRAT_42
    {"MONTSERRAT_42", &lv_font_montserrat_42},
#endif
#if LV_FONT_MONTSERRAT_44
    {"MONTSERRAT_44", &lv_font_montserrat_44},
#endif
#if LV_FONT_MONTSERRAT_46
    {"MONTSERRAT_46", &lv_font_montserrat_46},
#endif
#if LV_FONT_MONTSERRAT_48
    {"MONTSERRAT_48", &lv_font_montserrat_48},
#endif
};

//
// Color themes
//

void change_color_theme(uint32_t theme_index) {
    {
        if (objects.standby_screen)
            lv_obj_set_style_bg_color(objects.standby_screen, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj3)
            lv_obj_set_style_img_recolor(objects.obj3, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.touch_icon)
            lv_obj_set_style_img_recolor(objects.touch_icon, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.time)
            lv_obj_set_style_text_color(objects.time, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.wifi_icon)
            lv_obj_set_style_border_color(objects.wifi_icon, lv_color_hex(theme_colors[theme_index][1]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.wifi_icon)
            lv_obj_set_style_img_recolor(objects.wifi_icon, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.bluetooth_icon)
            lv_obj_set_style_border_color(objects.bluetooth_icon, lv_color_hex(theme_colors[theme_index][1]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.bluetooth_icon)
            lv_obj_set_style_img_recolor(objects.bluetooth_icon, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.update_icon)
            lv_obj_set_style_border_color(objects.update_icon, lv_color_hex(theme_colors[theme_index][1]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.update_icon)
            lv_obj_set_style_img_recolor(objects.update_icon, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.status)
            lv_obj_set_style_text_color(objects.status, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.forget_controller_button)
            lv_obj_set_style_bg_color(objects.forget_controller_button, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.forget_controller_button)
            lv_obj_set_style_border_color(objects.forget_controller_button, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj4)
            lv_obj_set_style_text_color(objects.obj4, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    {
        screen_brew_screen_state_t *state = &screen_brew_screen_state;
        (void)state;
        if (objects.brew_screen)
            lv_obj_set_style_bg_color(objects.brew_screen, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj5)
            lv_obj_set_style_bg_color(objects.obj5, lv_color_hex(theme_colors[theme_index][1]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj6)
            lv_obj_set_style_text_color(objects.obj6, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.start_button)
            lv_obj_set_style_img_recolor(objects.start_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.mode_switch)
            lv_obj_set_style_bg_color(objects.mode_switch, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.bluetooth_scale_icon)
            lv_obj_set_style_img_recolor(objects.bluetooth_scale_icon, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.flow_prediction_icon)
            lv_obj_set_style_img_recolor(objects.flow_prediction_icon, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.weight_label)
            lv_obj_set_style_text_color(objects.weight_label, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.smart_dose_cup)
            lv_obj_set_style_img_recolor(objects.smart_dose_cup, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.smart_dose_portafilter)
            lv_obj_set_style_img_recolor(objects.smart_dose_portafilter, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.smart_dose_manual)
            lv_obj_set_style_img_recolor(objects.smart_dose_manual, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj7)
            lv_obj_set_style_text_color(objects.obj7, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_select_button)
            lv_obj_set_style_img_recolor(objects.profile_select_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_name)
            lv_obj_set_style_text_color(objects.profile_name, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_name)
            lv_obj_set_style_bg_color(objects.profile_name, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.settings_button)
            lv_obj_set_style_img_recolor(objects.settings_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.target_temp)
            lv_obj_set_style_text_color(objects.target_temp, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.down_temp_button)
            lv_obj_set_style_img_recolor(objects.down_temp_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.up_temp_button)
            lv_obj_set_style_img_recolor(objects.up_temp_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj8)
            lv_obj_set_style_img_recolor(objects.obj8, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.target_duration)
            lv_obj_set_style_text_color(objects.target_duration, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj9)
            lv_obj_set_style_img_recolor(objects.obj9, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.up_duration_button)
            lv_obj_set_style_img_recolor(objects.up_duration_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.down_duration_button)
            lv_obj_set_style_img_recolor(objects.down_duration_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.target_weight_1)
            lv_obj_set_style_text_color(objects.target_weight_1, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj10)
            lv_obj_set_style_img_recolor(objects.obj10, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.up_weight_button)
            lv_obj_set_style_img_recolor(objects.up_weight_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.down_weight_button)
            lv_obj_set_style_img_recolor(objects.down_weight_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.remove_volumetric_button)
            lv_obj_set_style_img_recolor(objects.remove_volumetric_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.save_button)
            lv_obj_set_style_img_recolor(objects.save_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.accept_button)
            lv_obj_set_style_img_recolor(objects.accept_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.save_as_new_button)
            lv_obj_set_style_img_recolor(objects.save_as_new_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.confirm_dialog)
            lv_obj_set_style_bg_color(objects.confirm_dialog, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj11)
            lv_obj_set_style_text_color(objects.obj11, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj12)
            lv_obj_set_style_text_color(objects.obj12, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.confirm_back_button)
            lv_obj_set_style_img_recolor(objects.confirm_back_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.confirm_ignore_button)
            lv_obj_set_style_img_recolor(objects.confirm_ignore_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        {
            screen_brew_screen_state_t *parent_state = state;
            int startWidgetIndex;
            (void)startWidgetIndex;
            {
                startWidgetIndex = 11;
                user_widget_dials_state_t *state = &parent_state->brew_dials;
                (void)state;
                if (state->scale) {
                    state->scale->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator2) {
                    state->indicator2->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator2->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale1) {
                    state->scale1->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale1->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator5) {
                    state->indicator5->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator5->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale2) {
                    state->scale2->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale2->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator8) {
                    state->indicator8->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][7]);
                    state->indicator8->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][7]);
                }
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][2]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][7]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 7])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 7],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 8])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 8],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 9])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 9],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
            }
            {
                startWidgetIndex = 22;
                if (((lv_obj_t **)&objects)[startWidgetIndex + 0])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 0],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 0])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 0],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 1])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 1],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 1])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 1],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 2])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 2],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 2])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 2],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
            }
        }
    }
    {
        screen_status_screen_state_t *state = &screen_status_screen_state;
        (void)state;
        if (objects.pause_button)
            lv_obj_set_style_img_recolor(objects.pause_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.process_volume)
            lv_obj_set_style_text_color(objects.process_volume, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.check_button)
            lv_obj_set_style_img_recolor(objects.check_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.step_label)
            lv_obj_set_style_text_color(objects.step_label, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.phase_label)
            lv_obj_set_style_text_color(objects.phase_label, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.phase_progress)
            lv_obj_set_style_text_color(objects.phase_progress, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.brew_bar)
            lv_obj_set_style_bg_color(objects.brew_bar, lv_color_hex(theme_colors[theme_index][3]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.brew_bar)
            lv_obj_set_style_bg_color(objects.brew_bar, lv_color_hex(theme_colors[theme_index][2]),
                                      LV_PART_INDICATOR | LV_STATE_DEFAULT);
        if (objects.phase_label_1)
            lv_obj_set_style_text_color(objects.phase_label_1, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.phase_progress_chart)
            lv_obj_set_style_text_color(objects.phase_progress_chart, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.process_volume_1)
            lv_obj_set_style_text_color(objects.process_volume_1, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.chart_legend_temp)
            lv_obj_set_style_text_color(objects.chart_legend_temp, lv_color_hex(theme_colors[theme_index][6]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.chart_legend_pressure)
            lv_obj_set_style_text_color(objects.chart_legend_pressure, lv_color_hex(theme_colors[theme_index][7]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.chart_legend_flow)
            lv_obj_set_style_text_color(objects.chart_legend_flow, lv_color_hex(theme_colors[theme_index][2]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.chart_legend_weight)
            lv_obj_set_style_text_color(objects.chart_legend_weight, lv_color_hex(theme_colors[theme_index][8]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.pause_button_1)
            lv_obj_set_style_img_recolor(objects.pause_button_1, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.check_button_1)
            lv_obj_set_style_img_recolor(objects.check_button_1, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        {
            screen_status_screen_state_t *parent_state = state;
            int startWidgetIndex;
            (void)startWidgetIndex;
            {
                startWidgetIndex = 30;
                user_widget_dials_state_t *state = &parent_state->status_dials;
                (void)state;
                if (state->scale) {
                    state->scale->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator2) {
                    state->indicator2->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator2->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale1) {
                    state->scale1->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale1->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator5) {
                    state->indicator5->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator5->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale2) {
                    state->scale2->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale2->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator8) {
                    state->indicator8->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][7]);
                    state->indicator8->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][7]);
                }
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][2]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][7]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 7])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 7],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 8])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 8],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 9])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 9],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
    {
        screen_menu_screen_new_state_t *state = &screen_menu_screen_new_state;
        (void)state;
        if (objects.menu_screen_new)
            lv_obj_set_style_bg_color(objects.menu_screen_new, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.btn_brew_1)
            lv_obj_set_style_bg_img_recolor(objects.btn_brew_1, lv_color_hex(theme_colors[theme_index][0]),
                                            LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.btn_steam_1)
            lv_obj_set_style_bg_img_recolor(objects.btn_steam_1, lv_color_hex(theme_colors[theme_index][0]),
                                            LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.btn_water_1)
            lv_obj_set_style_bg_img_recolor(objects.btn_water_1, lv_color_hex(theme_colors[theme_index][0]),
                                            LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.btn_grind_1)
            lv_obj_set_style_bg_img_recolor(objects.btn_grind_1, lv_color_hex(theme_colors[theme_index][0]),
                                            LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.btn_settings_1)
            lv_obj_set_style_bg_img_recolor(objects.btn_settings_1, lv_color_hex(theme_colors[theme_index][0]),
                                            LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj14)
            lv_obj_set_style_img_recolor(objects.obj14, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj15)
            lv_obj_set_style_img_recolor(objects.obj15, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj16)
            lv_obj_set_style_img_recolor(objects.obj16, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.info_btn)
            lv_obj_set_style_img_recolor(objects.info_btn, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.standby_btn)
            lv_obj_set_style_img_recolor(objects.standby_btn, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        {
            screen_menu_screen_new_state_t *parent_state = state;
            int startWidgetIndex;
            (void)startWidgetIndex;
            {
                startWidgetIndex = 41;
                user_widget_dials_state_t *state = &parent_state->new_menu_dials;
                (void)state;
                if (state->scale) {
                    state->scale->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator2) {
                    state->indicator2->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator2->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale1) {
                    state->scale1->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale1->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator5) {
                    state->indicator5->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator5->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale2) {
                    state->scale2->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale2->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator8) {
                    state->indicator8->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][7]);
                    state->indicator8->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][7]);
                }
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][2]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][7]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 7])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 7],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 8])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 8],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 9])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 9],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
            }
            {
                startWidgetIndex = 52;
                if (((lv_obj_t **)&objects)[startWidgetIndex + 0])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 0],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 0])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 0],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 1])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 1],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 1])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 1],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 2])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 2],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 2])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 2],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][8]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_CHECKED);
            }
        }
    }
    {
        screen_steam_screen_state_t *state = &screen_steam_screen_state;
        (void)state;
        if (objects.steam_screen)
            lv_obj_set_style_bg_color(objects.steam_screen, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.steam_down_temp_button)
            lv_obj_set_style_img_recolor(objects.steam_down_temp_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.steam_up_temp_button)
            lv_obj_set_style_img_recolor(objects.steam_up_temp_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.steam_toggle)
            lv_obj_set_style_img_recolor(objects.steam_toggle, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.steam_toggle)
            lv_obj_set_style_img_recolor(objects.steam_toggle, lv_color_hex(theme_colors[theme_index][6]),
                                         LV_PART_MAIN | LV_STATE_CHECKED);
        {
            screen_steam_screen_state_t *parent_state = state;
            int startWidgetIndex;
            (void)startWidgetIndex;
            {
                startWidgetIndex = 60;
                user_widget_dials_state_t *state = &parent_state->steam_dials;
                (void)state;
                if (state->scale) {
                    state->scale->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator2) {
                    state->indicator2->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator2->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale1) {
                    state->scale1->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale1->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator5) {
                    state->indicator5->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator5->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale2) {
                    state->scale2->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale2->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator8) {
                    state->indicator8->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][7]);
                    state->indicator8->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][7]);
                }
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][2]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][7]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 7])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 7],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 8])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 8],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 9])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 9],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
    {
        screen_water_screen_state_t *state = &screen_water_screen_state;
        (void)state;
        if (objects.water_down_temp_button)
            lv_obj_set_style_img_recolor(objects.water_down_temp_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.water_up_temp_button)
            lv_obj_set_style_img_recolor(objects.water_up_temp_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.water_start_button)
            lv_obj_set_style_img_recolor(objects.water_start_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        {
            screen_water_screen_state_t *parent_state = state;
            int startWidgetIndex;
            (void)startWidgetIndex;
            {
                startWidgetIndex = 71;
                user_widget_dials_state_t *state = &parent_state->water_dials;
                (void)state;
                if (state->scale) {
                    state->scale->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator2) {
                    state->indicator2->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator2->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale1) {
                    state->scale1->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale1->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator5) {
                    state->indicator5->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator5->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale2) {
                    state->scale2->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale2->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator8) {
                    state->indicator8->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][7]);
                    state->indicator8->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][7]);
                }
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][2]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][7]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 7])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 7],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 8])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 8],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 9])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 9],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
    {
        screen_grind_screen_state_t *state = &screen_grind_screen_state;
        (void)state;
        if (objects.grind_screen)
            lv_obj_set_style_bg_color(objects.grind_screen, lv_color_hex(theme_colors[theme_index][0]),
                                      LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.grind_start_button)
            lv_obj_set_style_img_recolor(objects.grind_start_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.mode_switch1)
            lv_obj_set_style_bg_color(objects.mode_switch1, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.mode_switch1)
            lv_obj_set_style_border_color(objects.mode_switch1, lv_color_hex(theme_colors[theme_index][0]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.mode_switch1)
            lv_obj_set_style_bg_color(objects.mode_switch1, lv_color_hex(theme_colors[theme_index][0]),
                                      LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.obj17)
            lv_obj_set_style_img_recolor(objects.obj17, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj17)
            lv_obj_set_style_img_recolor(objects.obj17, lv_color_hex(theme_colors[theme_index][1]),
                                         LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.obj18)
            lv_obj_set_style_text_color(objects.obj18, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj18)
            lv_obj_set_style_text_color(objects.obj18, lv_color_hex(theme_colors[theme_index][1]),
                                        LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.grind_down_weight_button)
            lv_obj_set_style_img_recolor(objects.grind_down_weight_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.grind_up_weight_button)
            lv_obj_set_style_img_recolor(objects.grind_up_weight_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.grind_down_duration_button)
            lv_obj_set_style_img_recolor(objects.grind_down_duration_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.grind_up_duration_button)
            lv_obj_set_style_img_recolor(objects.grind_up_duration_button, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        {
            screen_grind_screen_state_t *parent_state = state;
            int startWidgetIndex;
            (void)startWidgetIndex;
            {
                startWidgetIndex = 82;
                user_widget_dials_state_t *state = &parent_state->grind_dials;
                (void)state;
                if (state->scale) {
                    state->scale->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator2) {
                    state->indicator2->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator2->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale1) {
                    state->scale1->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale1->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator5) {
                    state->indicator5->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator5->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale2) {
                    state->scale2->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale2->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator8) {
                    state->indicator8->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][7]);
                    state->indicator8->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][7]);
                }
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][2]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][7]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 7])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 7],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 8])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 8],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 9])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 9],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
    {
        screen_info_screen_state_t *state = &screen_info_screen_state;
        (void)state;
        if (objects.info_screen)
            lv_obj_set_style_bg_color(objects.info_screen, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj19)
            lv_obj_set_style_bg_color(objects.obj19, lv_color_hex(theme_colors[theme_index][1]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.wifi_icon_1)
            lv_obj_set_style_border_color(objects.wifi_icon_1, lv_color_hex(theme_colors[theme_index][1]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.wifi_icon_1)
            lv_obj_set_style_img_recolor(objects.wifi_icon_1, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.bluetooth_icon_1)
            lv_obj_set_style_border_color(objects.bluetooth_icon_1, lv_color_hex(theme_colors[theme_index][1]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.bluetooth_icon_1)
            lv_obj_set_style_img_recolor(objects.bluetooth_icon_1, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.update_icon_1)
            lv_obj_set_style_border_color(objects.update_icon_1, lv_color_hex(theme_colors[theme_index][1]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.update_icon_1)
            lv_obj_set_style_img_recolor(objects.update_icon_1, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj20)
            lv_obj_set_style_text_color(objects.obj20, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj20)
            lv_obj_set_style_bg_color(objects.obj20, lv_color_hex(theme_colors[theme_index][1]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj21)
            lv_obj_set_style_text_color(objects.obj21, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj22)
            lv_obj_set_style_text_color(objects.obj22, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj22)
            lv_obj_set_style_bg_color(objects.obj22, lv_color_hex(theme_colors[theme_index][1]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj23)
            lv_obj_set_style_text_color(objects.obj23, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj24)
            lv_obj_set_style_text_color(objects.obj24, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.info_menu_icon)
            lv_obj_set_style_img_recolor(objects.info_menu_icon, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.info_menu_icon)
            lv_obj_set_style_bg_color(objects.info_menu_icon, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        {
            screen_info_screen_state_t *parent_state = state;
            int startWidgetIndex;
            (void)startWidgetIndex;
            {
                startWidgetIndex = 93;
                user_widget_dials_state_t *state = &parent_state->dials1_state;
                (void)state;
                if (state->scale) {
                    state->scale->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator2) {
                    state->indicator2->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator2->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale1) {
                    state->scale1->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale1->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator5) {
                    state->indicator5->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator5->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale2) {
                    state->scale2->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale2->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator8) {
                    state->indicator8->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][7]);
                    state->indicator8->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][7]);
                }
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][2]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][7]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 7])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 7],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 8])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 8],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 9])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 9],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
    {
        screen_new_profile_screen_state_t *state = &screen_new_profile_screen_state;
        (void)state;
        if (objects.new_profile_screen)
            lv_obj_set_style_bg_color(objects.new_profile_screen, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj25)
            lv_obj_set_style_text_color(objects.obj25, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj25)
            lv_obj_set_style_text_color(objects.obj25, lv_color_hex(theme_colors[theme_index][7]),
                                        LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.simple_preview)
            lv_obj_set_style_bg_color(objects.simple_preview, lv_color_hex(theme_colors[theme_index][9]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.simple_preview)
            lv_obj_set_style_border_color(objects.simple_preview, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj26)
            lv_obj_set_style_img_recolor(objects.obj26, lv_color_hex(theme_colors[theme_index][3]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj27)
            lv_obj_set_style_text_color(objects.obj27, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj28)
            lv_obj_set_style_img_recolor(objects.obj28, lv_color_hex(theme_colors[theme_index][3]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj29)
            lv_obj_set_style_img_recolor(objects.obj29, lv_color_hex(theme_colors[theme_index][3]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj30)
            lv_obj_set_style_text_color(objects.obj30, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj31)
            lv_obj_set_style_text_color(objects.obj31, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj32)
            lv_obj_set_style_text_color(objects.obj32, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.chart_preview)
            lv_obj_set_style_bg_color(objects.chart_preview, lv_color_hex(theme_colors[theme_index][9]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.chart_preview)
            lv_obj_set_style_border_color(objects.chart_preview, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj33)
            lv_obj_set_style_img_recolor(objects.obj33, lv_color_hex(theme_colors[theme_index][3]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj34)
            lv_obj_set_style_text_color(objects.obj34, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj35)
            lv_obj_set_style_img_recolor(objects.obj35, lv_color_hex(theme_colors[theme_index][3]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj35)
            lv_obj_set_style_text_color(objects.obj35, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj36)
            lv_obj_set_style_img_recolor(objects.obj36, lv_color_hex(theme_colors[theme_index][3]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj36)
            lv_obj_set_style_text_color(objects.obj36, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj37)
            lv_obj_set_style_img_recolor(objects.obj37, lv_color_hex(theme_colors[theme_index][3]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj37)
            lv_obj_set_style_text_color(objects.obj37, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_chart)
            lv_obj_set_style_line_color(objects.profile_chart, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_chart)
            lv_obj_set_style_border_color(objects.profile_chart, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj38)
            lv_obj_set_style_bg_color(objects.obj38, lv_color_hex(theme_colors[theme_index][1]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj38)
            lv_obj_set_style_text_color(objects.obj38, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj38)
            lv_obj_set_style_border_color(objects.obj38, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj39)
            lv_obj_set_style_text_color(objects.obj39, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_preview)
            lv_obj_set_style_border_color(objects.profile_preview, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj40)
            lv_obj_set_style_bg_color(objects.obj40, lv_color_hex(theme_colors[theme_index][1]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj40)
            lv_obj_set_style_text_color(objects.obj40, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj40)
            lv_obj_set_style_border_color(objects.obj40, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj41)
            lv_obj_set_style_text_color(objects.obj41, lv_color_hex(theme_colors[theme_index][3]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj42)
            lv_obj_set_style_bg_color(objects.obj42, lv_color_hex(theme_colors[theme_index][1]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj43)
            lv_obj_set_style_text_color(objects.obj43, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj44)
            lv_obj_set_style_img_recolor(objects.obj44, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj45)
            lv_obj_set_style_img_recolor(objects.obj45, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj46)
            lv_obj_set_style_text_color(objects.obj46, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj47)
            lv_obj_set_style_text_color(objects.obj47, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj48)
            lv_obj_set_style_bg_color(objects.obj48, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj48)
            lv_obj_set_style_text_color(objects.obj48, lv_color_hex(theme_colors[theme_index][1]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj49)
            lv_obj_set_style_text_color(objects.obj49, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj50)
            lv_obj_set_style_img_recolor(objects.obj50, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj51)
            lv_obj_set_style_img_recolor(objects.obj51, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj52)
            lv_obj_set_style_text_color(objects.obj52, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj53)
            lv_obj_set_style_text_color(objects.obj53, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj54)
            lv_obj_set_style_bg_color(objects.obj54, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj54)
            lv_obj_set_style_text_color(objects.obj54, lv_color_hex(theme_colors[theme_index][1]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj55)
            lv_obj_set_style_text_color(objects.obj55, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj56)
            lv_obj_set_style_img_recolor(objects.obj56, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj57)
            lv_obj_set_style_img_recolor(objects.obj57, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj58)
            lv_obj_set_style_text_color(objects.obj58, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj59)
            lv_obj_set_style_text_color(objects.obj59, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj60)
            lv_obj_set_style_bg_color(objects.obj60, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj60)
            lv_obj_set_style_text_color(objects.obj60, lv_color_hex(theme_colors[theme_index][1]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj61)
            lv_obj_set_style_text_color(objects.obj61, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj62)
            lv_obj_set_style_img_recolor(objects.obj62, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj63)
            lv_obj_set_style_img_recolor(objects.obj63, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj64)
            lv_obj_set_style_text_color(objects.obj64, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj65)
            lv_obj_set_style_text_color(objects.obj65, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj66)
            lv_obj_set_style_bg_color(objects.obj66, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj66)
            lv_obj_set_style_text_color(objects.obj66, lv_color_hex(theme_colors[theme_index][1]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile0)
            lv_obj_set_style_bg_color(objects.profile_tile0, lv_color_hex(theme_colors[theme_index][9]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile0)
            lv_obj_set_style_border_color(objects.profile_tile0, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile0)
            lv_obj_set_style_border_color(objects.profile_tile0, lv_color_hex(theme_colors[theme_index][7]),
                                          LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.profile_tile0)
            lv_obj_set_style_border_color(objects.profile_tile0, lv_color_hex(theme_colors[theme_index][3]),
                                          LV_PART_MAIN | LV_STATE_DISABLED);
        if (objects.obj67)
            lv_obj_set_style_bg_color(objects.obj67, lv_color_hex(theme_colors[theme_index][9]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj67)
            lv_obj_set_style_text_color(objects.obj67, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj68)
            lv_obj_set_style_text_color(objects.obj68, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile1)
            lv_obj_set_style_bg_color(objects.profile_tile1, lv_color_hex(theme_colors[theme_index][9]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile1)
            lv_obj_set_style_border_color(objects.profile_tile1, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile1)
            lv_obj_set_style_border_color(objects.profile_tile1, lv_color_hex(theme_colors[theme_index][7]),
                                          LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.profile_tile1)
            lv_obj_set_style_border_color(objects.profile_tile1, lv_color_hex(theme_colors[theme_index][3]),
                                          LV_PART_MAIN | LV_STATE_DISABLED);
        if (objects.obj69)
            lv_obj_set_style_bg_color(objects.obj69, lv_color_hex(theme_colors[theme_index][9]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj69)
            lv_obj_set_style_text_color(objects.obj69, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj70)
            lv_obj_set_style_text_color(objects.obj70, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile2)
            lv_obj_set_style_bg_color(objects.profile_tile2, lv_color_hex(theme_colors[theme_index][9]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile2)
            lv_obj_set_style_border_color(objects.profile_tile2, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile2)
            lv_obj_set_style_border_color(objects.profile_tile2, lv_color_hex(theme_colors[theme_index][7]),
                                          LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.profile_tile2)
            lv_obj_set_style_border_color(objects.profile_tile2, lv_color_hex(theme_colors[theme_index][3]),
                                          LV_PART_MAIN | LV_STATE_DISABLED);
        if (objects.obj71)
            lv_obj_set_style_bg_color(objects.obj71, lv_color_hex(theme_colors[theme_index][9]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj71)
            lv_obj_set_style_text_color(objects.obj71, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj72)
            lv_obj_set_style_text_color(objects.obj72, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile3)
            lv_obj_set_style_bg_color(objects.profile_tile3, lv_color_hex(theme_colors[theme_index][9]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile3)
            lv_obj_set_style_border_color(objects.profile_tile3, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_tile3)
            lv_obj_set_style_border_color(objects.profile_tile3, lv_color_hex(theme_colors[theme_index][7]),
                                          LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.profile_tile3)
            lv_obj_set_style_border_color(objects.profile_tile3, lv_color_hex(theme_colors[theme_index][3]),
                                          LV_PART_MAIN | LV_STATE_DISABLED);
        if (objects.obj73)
            lv_obj_set_style_bg_color(objects.obj73, lv_color_hex(theme_colors[theme_index][9]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj73)
            lv_obj_set_style_text_color(objects.obj73, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj74)
            lv_obj_set_style_text_color(objects.obj74, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj75)
            lv_obj_set_style_bg_color(objects.obj75, lv_color_hex(theme_colors[theme_index][3]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj76)
            lv_obj_set_style_bg_color(objects.obj76, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj77)
            lv_obj_set_style_bg_color(objects.obj77, lv_color_hex(theme_colors[theme_index][3]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj78)
            lv_obj_set_style_bg_color(objects.obj78, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj79)
            lv_obj_set_style_bg_color(objects.obj79, lv_color_hex(theme_colors[theme_index][3]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj80)
            lv_obj_set_style_bg_color(objects.obj80, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj81)
            lv_obj_set_style_bg_color(objects.obj81, lv_color_hex(theme_colors[theme_index][3]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj82)
            lv_obj_set_style_bg_color(objects.obj82, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj83)
            lv_obj_set_style_bg_color(objects.obj83, lv_color_hex(theme_colors[theme_index][3]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj84)
            lv_obj_set_style_bg_color(objects.obj84, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj85)
            lv_obj_set_style_bg_color(objects.obj85, lv_color_hex(theme_colors[theme_index][3]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj86)
            lv_obj_set_style_bg_color(objects.obj86, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj87)
            lv_obj_set_style_bg_color(objects.obj87, lv_color_hex(theme_colors[theme_index][3]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj88)
            lv_obj_set_style_bg_color(objects.obj88, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj89)
            lv_obj_set_style_bg_color(objects.obj89, lv_color_hex(theme_colors[theme_index][3]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj90)
            lv_obj_set_style_bg_color(objects.obj90, lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_layout_menu_button)
            lv_obj_set_style_img_recolor(objects.profile_layout_menu_button, lv_color_hex(theme_colors[theme_index][3]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.select_profile_1)
            lv_obj_set_style_img_recolor(objects.select_profile_1, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.close_profile_selector)
            lv_obj_set_style_img_recolor(objects.close_profile_selector, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.previous_profile_1)
            lv_obj_set_style_img_recolor(objects.previous_profile_1, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.next_profile_1)
            lv_obj_set_style_img_recolor(objects.next_profile_1, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_layout_menu_card)
            lv_obj_set_style_bg_color(objects.profile_layout_menu_card, lv_color_hex(theme_colors[theme_index][9]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_layout_menu_card)
            lv_obj_set_style_border_color(objects.profile_layout_menu_card, lv_color_hex(theme_colors[theme_index][10]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.profile_layout_menu_single)
            lv_obj_set_style_bg_color(objects.profile_layout_menu_single, lv_color_hex(theme_colors[theme_index][7]),
                                      LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.obj91)
            lv_obj_set_style_img_recolor(objects.obj91, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj91)
            lv_obj_set_style_img_recolor(objects.obj91, lv_color_hex(theme_colors[theme_index][7]),
                                         LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.obj92)
            lv_obj_set_style_text_color(objects.obj92, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj92)
            lv_obj_set_style_text_color(objects.obj92, lv_color_hex(theme_colors[theme_index][7]),
                                        LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.profile_layout_menu_grid)
            lv_obj_set_style_bg_color(objects.profile_layout_menu_grid, lv_color_hex(theme_colors[theme_index][7]),
                                      LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.obj93)
            lv_obj_set_style_img_recolor(objects.obj93, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj93)
            lv_obj_set_style_img_recolor(objects.obj93, lv_color_hex(theme_colors[theme_index][7]),
                                         LV_PART_MAIN | LV_STATE_CHECKED);
        if (objects.obj94)
            lv_obj_set_style_text_color(objects.obj94, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj94)
            lv_obj_set_style_text_color(objects.obj94, lv_color_hex(theme_colors[theme_index][7]),
                                        LV_PART_MAIN | LV_STATE_CHECKED);
        {
            screen_new_profile_screen_state_t *parent_state = state;
            int startWidgetIndex;
            (void)startWidgetIndex;
            {
                startWidgetIndex = 104;
                user_widget_dials_state_t *state = &parent_state->profile_dials_1;
                (void)state;
                if (state->scale) {
                    state->scale->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator2) {
                    state->indicator2->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator2->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale1) {
                    state->scale1->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale1->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator5) {
                    state->indicator5->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][6]);
                    state->indicator5->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][6]);
                }
                if (state->scale2) {
                    state->scale2->tick_color = lv_color_hex(theme_colors[theme_index][5]);
                    state->scale2->tick_major_color = lv_color_hex(0x000000);
                }
                if (state->indicator8) {
                    state->indicator8->type_data.scale_lines.color_start = lv_color_hex(theme_colors[theme_index][7]);
                    state->indicator8->type_data.scale_lines.color_end = lv_color_hex(theme_colors[theme_index][7]);
                }
                if (((lv_obj_t **)&objects)[startWidgetIndex + 3])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 3],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 4])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 4],
                                                 lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][6]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 5])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 5],
                                                 lv_color_hex(theme_colors[theme_index][2]), LV_PART_MAIN | LV_STATE_CHECKED);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 6])
                    lv_obj_set_style_img_recolor(((lv_obj_t **)&objects)[startWidgetIndex + 6],
                                                 lv_color_hex(theme_colors[theme_index][7]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 7])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 7],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 8])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 8],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
                if (((lv_obj_t **)&objects)[startWidgetIndex + 9])
                    lv_obj_set_style_text_color(((lv_obj_t **)&objects)[startWidgetIndex + 9],
                                                lv_color_hex(theme_colors[theme_index][0]), LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
    {
        if (objects.welcome_screen)
            lv_obj_set_style_bg_color(objects.welcome_screen, lv_color_hex(theme_colors[theme_index][1]),
                                      LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj95)
            lv_obj_set_style_text_color(objects.obj95, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj96)
            lv_obj_set_style_img_recolor(objects.obj96, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.welcome_icon)
            lv_obj_set_style_img_recolor(objects.welcome_icon, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.wifi_icon_2)
            lv_obj_set_style_border_color(objects.wifi_icon_2, lv_color_hex(theme_colors[theme_index][1]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.wifi_icon_2)
            lv_obj_set_style_img_recolor(objects.wifi_icon_2, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.bluetooth_icon_2)
            lv_obj_set_style_border_color(objects.bluetooth_icon_2, lv_color_hex(theme_colors[theme_index][1]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.bluetooth_icon_2)
            lv_obj_set_style_img_recolor(objects.bluetooth_icon_2, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.update_icon_2)
            lv_obj_set_style_border_color(objects.update_icon_2, lv_color_hex(theme_colors[theme_index][1]),
                                          LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.update_icon_2)
            lv_obj_set_style_img_recolor(objects.update_icon_2, lv_color_hex(theme_colors[theme_index][0]),
                                         LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.status_1)
            lv_obj_set_style_text_color(objects.status_1, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.obj97)
            lv_obj_set_style_text_color(objects.obj97, lv_color_hex(theme_colors[theme_index][0]),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    lv_style_set_text_color(get_style_text_theme_color_MAIN_DEFAULT(), lv_color_hex(theme_colors[theme_index][0]));
    lv_style_set_img_recolor(get_style_images_theme_color_MAIN_DEFAULT(), lv_color_hex(theme_colors[theme_index][0]));
    lv_style_set_bg_color(get_style_screen_theme_color_MAIN_DEFAULT(), lv_color_hex(theme_colors[theme_index][1]));
    if (objects.standby_screen)
        lv_obj_invalidate(objects.standby_screen);
    if (objects.brew_screen)
        lv_obj_invalidate(objects.brew_screen);
    if (objects.status_screen)
        lv_obj_invalidate(objects.status_screen);
    if (objects.menu_screen_new)
        lv_obj_invalidate(objects.menu_screen_new);
    if (objects.steam_screen)
        lv_obj_invalidate(objects.steam_screen);
    if (objects.water_screen)
        lv_obj_invalidate(objects.water_screen);
    if (objects.grind_screen)
        lv_obj_invalidate(objects.grind_screen);
    if (objects.info_screen)
        lv_obj_invalidate(objects.info_screen);
    if (objects.new_profile_screen)
        lv_obj_invalidate(objects.new_profile_screen);
    if (objects.welcome_screen)
        lv_obj_invalidate(objects.welcome_screen);
}
static const char *theme_names[] = {"Dark", "Light", "AmoledDark"};
uint32_t theme_colors[3][11] = {
    {0xfffafafa, 0xff131313, 0xff1ffba3, 0xffcccccc, 0xff0069ad, 0xffebebeb, 0xfff62c2c, 0xff2ca4f6, 0xfffbbe23, 0xff181716,
     0xff2e2b28},
    {0xff131313, 0xfffafafa, 0xff1ffba3, 0xff616161, 0xff0069ad, 0xffebebeb, 0xfff62c2c, 0xff2a92f6, 0xfffbbe23, 0xfff4f3f1,
     0xffeae7e1},
    {0xfffafafa, 0xff000000, 0xff1ffba3, 0xffcccccc, 0xff0069ad, 0xffebebeb, 0xfff62c2c, 0xff2ca4f6, 0xfffbbe23, 0xff000000,
     0xff000000},
};

//
//
//

void create_screens() {
    // Initialize styles
    eez_flow_init_styles(add_style, remove_style);
    eez_flow_init_style_names(style_names, sizeof(style_names) / sizeof(const char *));

    eez_flow_init_fonts(fonts, sizeof(fonts) / sizeof(ext_font_desc_t));

    eez_flow_init_themes(theme_names, sizeof(theme_names) / sizeof(const char *), change_color_theme, &theme_colors[0][0],
                         sizeof(theme_colors[0]) / sizeof(uint32_t));

    // Set default LVGL theme
    lv_disp_t *dispp = lv_disp_get_default();
    lv_theme_t *theme =
        lv_theme_default_init(dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED), false, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, theme);

    // Initialize screens
    eez_flow_init_screen_names(screen_names, sizeof(screen_names) / sizeof(const char *));
    eez_flow_init_object_names(object_names, sizeof(object_names) / sizeof(const char *));

    eez_flow_set_create_screen_func(create_screen);
    eez_flow_set_delete_screen_func(delete_screen);

    // Create screens
    create_screen_standby_screen();
    create_screen_brew_screen();
    create_screen_status_screen();
    create_screen_menu_screen_new();
    create_screen_steam_screen();
    create_screen_water_screen();
    create_screen_grind_screen();
    create_screen_info_screen();
    create_screen_new_profile_screen();
    create_screen_welcome_screen();
}