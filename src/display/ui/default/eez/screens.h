#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Screens

enum ScreensEnum {
    _SCREEN_ID_FIRST = 1,
    SCREEN_ID_STANDBY_SCREEN = 1,
    SCREEN_ID_BREW_SCREEN = 2,
    SCREEN_ID_STATUS_SCREEN = 3,
    SCREEN_ID_MENU_SCREEN_NEW = 4,
    SCREEN_ID_STEAM_SCREEN = 5,
    SCREEN_ID_WATER_SCREEN = 6,
    SCREEN_ID_GRIND_SCREEN = 7,
    SCREEN_ID_INFO_SCREEN = 8,
    SCREEN_ID_NEW_PROFILE_SCREEN = 9,
    SCREEN_ID_WELCOME_SCREEN = 10,
    SCREEN_ID_MANUAL_SCREEN = 11,
    _SCREEN_ID_LAST = 11
};

typedef struct _objects_t {
    lv_obj_t *standby_screen;
    lv_obj_t *brew_screen;
    lv_obj_t *status_screen;
    lv_obj_t *menu_screen_new;
    lv_obj_t *steam_screen;
    lv_obj_t *water_screen;
    lv_obj_t *grind_screen;
    lv_obj_t *info_screen;
    lv_obj_t *new_profile_screen;
    lv_obj_t *welcome_screen;
    lv_obj_t *manual_screen;
    lv_obj_t *brew_dials;
    lv_obj_t *brew_dials__temp_gauge;
    lv_obj_t *brew_dials__temp_gauge_full;
    lv_obj_t *brew_dials__pressure_gauge;
    lv_obj_t *brew_dials__standby_icon;
    lv_obj_t *brew_dials__menu_icon;
    lv_obj_t *brew_dials__temp_icon;
    lv_obj_t *brew_dials__pressure_icon;
    lv_obj_t *brew_dials__pressure_text;
    lv_obj_t *brew_dials__temp_text;
    lv_obj_t *brew_dials__temp_text_full;
    lv_obj_t *obj0;
    lv_obj_t *obj0__steam_switch_on;
    lv_obj_t *obj0__scale_lost;
    lv_obj_t *obj0__scale_battery;
    lv_obj_t *obj0__flush_reminder;
    lv_obj_t *obj0__water_low;
    lv_obj_t *obj0__temp_unstable;
    lv_obj_t *obj0__clean_pending;
    lv_obj_t *status_dials;
    lv_obj_t *status_dials__temp_gauge;
    lv_obj_t *status_dials__temp_gauge_full;
    lv_obj_t *status_dials__pressure_gauge;
    lv_obj_t *status_dials__standby_icon;
    lv_obj_t *status_dials__menu_icon;
    lv_obj_t *status_dials__temp_icon;
    lv_obj_t *status_dials__pressure_icon;
    lv_obj_t *status_dials__pressure_text;
    lv_obj_t *status_dials__temp_text;
    lv_obj_t *status_dials__temp_text_full;
    lv_obj_t *new_menu_dials;
    lv_obj_t *new_menu_dials__temp_gauge;
    lv_obj_t *new_menu_dials__temp_gauge_full;
    lv_obj_t *new_menu_dials__pressure_gauge;
    lv_obj_t *new_menu_dials__standby_icon;
    lv_obj_t *new_menu_dials__menu_icon;
    lv_obj_t *new_menu_dials__temp_icon;
    lv_obj_t *new_menu_dials__pressure_icon;
    lv_obj_t *new_menu_dials__pressure_text;
    lv_obj_t *new_menu_dials__temp_text;
    lv_obj_t *new_menu_dials__temp_text_full;
    lv_obj_t *obj1;
    lv_obj_t *obj1__steam_switch_on;
    lv_obj_t *obj1__scale_lost;
    lv_obj_t *obj1__scale_battery;
    lv_obj_t *obj1__flush_reminder;
    lv_obj_t *obj1__water_low;
    lv_obj_t *obj1__temp_unstable;
    lv_obj_t *obj1__clean_pending;
    lv_obj_t *steam_dials;
    lv_obj_t *steam_dials__temp_gauge;
    lv_obj_t *steam_dials__temp_gauge_full;
    lv_obj_t *steam_dials__pressure_gauge;
    lv_obj_t *steam_dials__standby_icon;
    lv_obj_t *steam_dials__menu_icon;
    lv_obj_t *steam_dials__temp_icon;
    lv_obj_t *steam_dials__pressure_icon;
    lv_obj_t *steam_dials__pressure_text;
    lv_obj_t *steam_dials__temp_text;
    lv_obj_t *steam_dials__temp_text_full;
    lv_obj_t *water_dials;
    lv_obj_t *water_dials__temp_gauge;
    lv_obj_t *water_dials__temp_gauge_full;
    lv_obj_t *water_dials__pressure_gauge;
    lv_obj_t *water_dials__standby_icon;
    lv_obj_t *water_dials__menu_icon;
    lv_obj_t *water_dials__temp_icon;
    lv_obj_t *water_dials__pressure_icon;
    lv_obj_t *water_dials__pressure_text;
    lv_obj_t *water_dials__temp_text;
    lv_obj_t *water_dials__temp_text_full;
    lv_obj_t *grind_dials;
    lv_obj_t *grind_dials__temp_gauge;
    lv_obj_t *grind_dials__temp_gauge_full;
    lv_obj_t *grind_dials__pressure_gauge;
    lv_obj_t *grind_dials__standby_icon;
    lv_obj_t *grind_dials__menu_icon;
    lv_obj_t *grind_dials__temp_icon;
    lv_obj_t *grind_dials__pressure_icon;
    lv_obj_t *grind_dials__pressure_text;
    lv_obj_t *grind_dials__temp_text;
    lv_obj_t *grind_dials__temp_text_full;
    lv_obj_t *obj2;
    lv_obj_t *obj2__temp_gauge;
    lv_obj_t *obj2__temp_gauge_full;
    lv_obj_t *obj2__pressure_gauge;
    lv_obj_t *obj2__standby_icon;
    lv_obj_t *obj2__menu_icon;
    lv_obj_t *obj2__temp_icon;
    lv_obj_t *obj2__pressure_icon;
    lv_obj_t *obj2__pressure_text;
    lv_obj_t *obj2__temp_text;
    lv_obj_t *obj2__temp_text_full;
    lv_obj_t *profile_dials_1;
    lv_obj_t *profile_dials_1__temp_gauge;
    lv_obj_t *profile_dials_1__temp_gauge_full;
    lv_obj_t *profile_dials_1__pressure_gauge;
    lv_obj_t *profile_dials_1__standby_icon;
    lv_obj_t *profile_dials_1__menu_icon;
    lv_obj_t *profile_dials_1__temp_icon;
    lv_obj_t *profile_dials_1__pressure_icon;
    lv_obj_t *profile_dials_1__pressure_text;
    lv_obj_t *profile_dials_1__temp_text;
    lv_obj_t *profile_dials_1__temp_text_full;
    lv_obj_t *manual_dials;
    lv_obj_t *manual_dials__temp_gauge;
    lv_obj_t *manual_dials__temp_gauge_full;
    lv_obj_t *manual_dials__pressure_gauge;
    lv_obj_t *manual_dials__standby_icon;
    lv_obj_t *manual_dials__menu_icon;
    lv_obj_t *manual_dials__temp_icon;
    lv_obj_t *manual_dials__pressure_icon;
    lv_obj_t *manual_dials__pressure_text;
    lv_obj_t *manual_dials__temp_text;
    lv_obj_t *manual_dials__temp_text_full;
    lv_obj_t *obj3;
    lv_obj_t *touch_icon;
    lv_obj_t *time;
    lv_obj_t *standby_icons;
    lv_obj_t *wifi_icon;
    lv_obj_t *bluetooth_icon;
    lv_obj_t *update_icon;
    lv_obj_t *status;
    lv_obj_t *forget_controller_button;
    lv_obj_t *obj4;
    lv_obj_t *obj5;
    lv_obj_t *obj6;
    lv_obj_t *start_button;
    lv_obj_t *manual_profile_select_button;
    lv_obj_t *control_container;
    lv_obj_t *mode_switch;
    lv_obj_t *bluetooth_scale_icon;
    lv_obj_t *flow_prediction_icon;
    lv_obj_t *weight_label;
    lv_obj_t *smart_dose_cup;
    lv_obj_t *smart_dose_portafilter;
    lv_obj_t *smart_dose_manual;
    lv_obj_t *profile_info;
    lv_obj_t *obj7;
    lv_obj_t *profile_select_button;
    lv_obj_t *profile_name;
    lv_obj_t *settings_button;
    lv_obj_t *adjustments;
    lv_obj_t *temp_container;
    lv_obj_t *target_temp;
    lv_obj_t *down_temp_button;
    lv_obj_t *up_temp_button;
    lv_obj_t *obj8;
    lv_obj_t *brew_target_time_container;
    lv_obj_t *target_duration;
    lv_obj_t *obj9;
    lv_obj_t *up_duration_button;
    lv_obj_t *down_duration_button;
    lv_obj_t *brew_target_weight_container;
    lv_obj_t *target_weight_1;
    lv_obj_t *obj10;
    lv_obj_t *up_weight_button;
    lv_obj_t *down_weight_button;
    lv_obj_t *remove_volumetric_button;
    lv_obj_t *save_button;
    lv_obj_t *accept_button;
    lv_obj_t *save_as_new_button;
    lv_obj_t *confirm_dialog;
    lv_obj_t *obj11;
    lv_obj_t *obj12;
    lv_obj_t *confirm_back_button;
    lv_obj_t *confirm_ignore_button;
    lv_obj_t *obj13;
    lv_obj_t *progress_view;
    lv_obj_t *pause_button;
    lv_obj_t *process_volume;
    lv_obj_t *check_button;
    lv_obj_t *current_duration;
    lv_obj_t *target_duration_1;
    lv_obj_t *target_weight_2;
    lv_obj_t *target_temp_1;
    lv_obj_t *image7;
    lv_obj_t *image8;
    lv_obj_t *image9;
    lv_obj_t *step_label;
    lv_obj_t *phase_label;
    lv_obj_t *phase_progress;
    lv_obj_t *bar_container;
    lv_obj_t *brew_bar;
    lv_obj_t *chart_view;
    lv_obj_t *current_duration_1;
    lv_obj_t *phase_label_1;
    lv_obj_t *phase_progress_chart;
    lv_obj_t *shot_chart;
    lv_obj_t *process_volume_1;
    lv_obj_t *chart_legend;
    lv_obj_t *chart_legend_temp;
    lv_obj_t *chart_legend_pressure;
    lv_obj_t *chart_legend_flow;
    lv_obj_t *chart_legend_weight;
    lv_obj_t *pause_button_1;
    lv_obj_t *check_button_1;
    lv_obj_t *btn_brew_1;
    lv_obj_t *btn_steam_1;
    lv_obj_t *btn_water_1;
    lv_obj_t *btn_grind_1;
    lv_obj_t *btn_settings_1;
    lv_obj_t *status_icons;
    lv_obj_t *obj14;
    lv_obj_t *obj15;
    lv_obj_t *obj16;
    lv_obj_t *info_btn;
    lv_obj_t *standby_btn;
    lv_obj_t *main_label5;
    lv_obj_t *image5_1;
    lv_obj_t *target_temp2;
    lv_obj_t *steam_down_temp_button;
    lv_obj_t *steam_up_temp_button;
    lv_obj_t *steam_toggle;
    lv_obj_t *main_label6;
    lv_obj_t *water_down_temp_button;
    lv_obj_t *target_temp3;
    lv_obj_t *image10;
    lv_obj_t *water_up_temp_button;
    lv_obj_t *water_start_button;
    lv_obj_t *main_label4;
    lv_obj_t *grind_start_button;
    lv_obj_t *mode_switch1;
    lv_obj_t *obj17;
    lv_obj_t *obj18;
    lv_obj_t *target_weight;
    lv_obj_t *target_duration3_1;
    lv_obj_t *target_symbol_1;
    lv_obj_t *grind_down_weight_button;
    lv_obj_t *grind_up_weight_button;
    lv_obj_t *target_time;
    lv_obj_t *target_duration3;
    lv_obj_t *target_symbol;
    lv_obj_t *grind_down_duration_button;
    lv_obj_t *grind_up_duration_button;
    lv_obj_t *obj19;
    lv_obj_t *standby_icons_1;
    lv_obj_t *wifi_icon_1;
    lv_obj_t *bluetooth_icon_1;
    lv_obj_t *update_icon_1;
    lv_obj_t *obj20;
    lv_obj_t *obj21;
    lv_obj_t *obj22;
    lv_obj_t *obj23;
    lv_obj_t *qrcode;
    lv_obj_t *obj24;
    lv_obj_t *info_menu_icon;
    lv_obj_t *single_view;
    lv_obj_t *obj25;
    lv_obj_t *profile_details;
    lv_obj_t *simple_preview;
    lv_obj_t *obj26;
    lv_obj_t *obj27;
    lv_obj_t *obj28;
    lv_obj_t *obj29;
    lv_obj_t *obj30;
    lv_obj_t *obj31;
    lv_obj_t *obj32;
    lv_obj_t *chart_preview;
    lv_obj_t *profile_temp_time_1;
    lv_obj_t *obj33;
    lv_obj_t *obj34;
    lv_obj_t *obj35;
    lv_obj_t *obj36;
    lv_obj_t *obj37;
    lv_obj_t *profile_chart;
    lv_obj_t *manual_preview;
    lv_obj_t *manual_preview_icon;
    lv_obj_t *obj38;
    lv_obj_t *obj39;
    lv_obj_t *obj40;
    lv_obj_t *obj41;
    lv_obj_t *manual_preview_hint;
    lv_obj_t *profile_image_toggle;
    lv_obj_t *obj42;
    lv_obj_t *image_preview;
    lv_obj_t *profile_preview;
    lv_obj_t *profile_details_toggle;
    lv_obj_t *obj43;
    lv_obj_t *list_view;
    lv_obj_t *obj44;
    lv_obj_t *obj45;
    lv_obj_t *obj46;
    lv_obj_t *obj47;
    lv_obj_t *obj48;
    lv_obj_t *obj49;
    lv_obj_t *obj50;
    lv_obj_t *obj51;
    lv_obj_t *obj52;
    lv_obj_t *obj53;
    lv_obj_t *obj54;
    lv_obj_t *obj55;
    lv_obj_t *obj56;
    lv_obj_t *obj57;
    lv_obj_t *obj58;
    lv_obj_t *obj59;
    lv_obj_t *obj60;
    lv_obj_t *obj61;
    lv_obj_t *obj62;
    lv_obj_t *obj63;
    lv_obj_t *obj64;
    lv_obj_t *obj65;
    lv_obj_t *obj66;
    lv_obj_t *obj67;
    lv_obj_t *obj68;
    lv_obj_t *obj69;
    lv_obj_t *obj70;
    lv_obj_t *select_profile_1;
    lv_obj_t *previous_profile_1;
    lv_obj_t *manual_profile_1;
    lv_obj_t *next_profile_1;
    lv_obj_t *obj71;
    lv_obj_t *obj72;
    lv_obj_t *welcome_icon;
    lv_obj_t *standby_icons_2;
    lv_obj_t *wifi_icon_2;
    lv_obj_t *bluetooth_icon_2;
    lv_obj_t *update_icon_2;
    lv_obj_t *status_1;
    lv_obj_t *qrcode_welcome;
    lv_obj_t *obj73;
    lv_obj_t *manual_current_temp;
    lv_obj_t *manual_current_pressure;
    lv_obj_t *manual_time;
    lv_obj_t *manual_weight;
    lv_obj_t *manual_targets;
    lv_obj_t *manual_pressure;
    lv_obj_t *manual_flow;
    lv_obj_t *manual_pad;
    lv_obj_t *manual_hint;
    lv_obj_t *manual_hint_detail;
    lv_obj_t *manual_stop_button;
} objects_t;

extern objects_t objects;

typedef struct {
    lv_meter_scale_t *scale;
    lv_meter_indicator_t *indicator;
    lv_meter_indicator_t *indicator1;
    lv_meter_indicator_t *indicator2;
    lv_meter_scale_t *scale1;
    lv_meter_indicator_t *indicator3;
    lv_meter_indicator_t *indicator4;
    lv_meter_indicator_t *indicator5;
    lv_meter_scale_t *scale2;
    lv_meter_indicator_t *indicator6;
    lv_meter_indicator_t *indicator7;
    lv_meter_indicator_t *indicator8;
} user_widget_dials_state_t;

typedef struct {
    user_widget_dials_state_t brew_dials;
} screen_brew_screen_state_t;

typedef struct {
    user_widget_dials_state_t status_dials;
} screen_status_screen_state_t;

typedef struct {
    user_widget_dials_state_t new_menu_dials;
} screen_menu_screen_new_state_t;

typedef struct {
    user_widget_dials_state_t steam_dials;
} screen_steam_screen_state_t;

typedef struct {
    user_widget_dials_state_t water_dials;
} screen_water_screen_state_t;

typedef struct {
    user_widget_dials_state_t grind_dials;
} screen_grind_screen_state_t;

typedef struct {
    user_widget_dials_state_t dials1_state;
} screen_info_screen_state_t;

typedef struct {
    user_widget_dials_state_t profile_dials_1;
} screen_new_profile_screen_state_t;

typedef struct {
    user_widget_dials_state_t manual_dials;
} screen_manual_screen_state_t;

extern screen_brew_screen_state_t screen_brew_screen_state;
extern screen_status_screen_state_t screen_status_screen_state;
extern screen_menu_screen_new_state_t screen_menu_screen_new_state;
extern screen_steam_screen_state_t screen_steam_screen_state;
extern screen_water_screen_state_t screen_water_screen_state;
extern screen_grind_screen_state_t screen_grind_screen_state;
extern screen_info_screen_state_t screen_info_screen_state;
extern screen_new_profile_screen_state_t screen_new_profile_screen_state;
extern screen_manual_screen_state_t screen_manual_screen_state;

void create_screen_standby_screen();
void delete_screen_standby_screen();
void tick_screen_standby_screen();

void create_screen_brew_screen();
void delete_screen_brew_screen();
void tick_screen_brew_screen();

void create_screen_status_screen();
void delete_screen_status_screen();
void tick_screen_status_screen();

void create_screen_menu_screen_new();
void delete_screen_menu_screen_new();
void tick_screen_menu_screen_new();

void create_screen_steam_screen();
void delete_screen_steam_screen();
void tick_screen_steam_screen();

void create_screen_water_screen();
void delete_screen_water_screen();
void tick_screen_water_screen();

void create_screen_grind_screen();
void delete_screen_grind_screen();
void tick_screen_grind_screen();

void create_screen_info_screen();
void delete_screen_info_screen();
void tick_screen_info_screen();

void create_screen_new_profile_screen();
void delete_screen_new_profile_screen();
void tick_screen_new_profile_screen();

void create_screen_welcome_screen();
void delete_screen_welcome_screen();
void tick_screen_welcome_screen();

void create_screen_manual_screen();
void delete_screen_manual_screen();
void tick_screen_manual_screen();

void create_user_widget_dials(lv_obj_t *parent_obj, void *flowState, int startWidgetIndex, user_widget_dials_state_t *state);
void tick_user_widget_dials(void *flowState, int startWidgetIndex, user_widget_dials_state_t *state);

void create_user_widget_warnings(lv_obj_t *parent_obj, void *flowState, int startWidgetIndex);
void tick_user_widget_warnings(void *flowState, int startWidgetIndex);

void create_screen_by_id(enum ScreensEnum screenId);
void delete_screen_by_id(enum ScreensEnum screenId);
void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();

// Color themes

enum Themes {
    THEME_ID_DARK,
    THEME_ID_LIGHT,
    THEME_ID_AMOLED_DARK,
};
enum Colors {
    COLOR_ID_NICE_WHITE,
    COLOR_ID_DARK,
    COLOR_ID_PROGRESS,
    COLOR_ID_SEMI_DARK,
    COLOR_ID_HEATING,
    COLOR_ID_TICKS,
    COLOR_ID_TEMPERATURE,
    COLOR_ID_PRESSURE,
    COLOR_ID_WARNING,
    COLOR_ID_CARD_SHADE,
    COLOR_ID_BORDER_SHADE,
};
void change_color_theme(uint32_t themeIndex);
extern uint32_t theme_colors[3][11];

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/