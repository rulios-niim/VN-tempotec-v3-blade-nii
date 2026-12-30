#ifndef V3PLAYERLAYOUTS_H
#define V3PLAYERLAYOUTS_H

#include <stdbool.h>
#include "lvgl/lvgl.h"

/* Four TempoTec V3 Blaze (320x480) modern player layouts + live in-player
 * theme picker overlay. Designed as a clean self-contained module so player.c
 * delegates layout chrome cleanly and stays easy to maintain.
 *
 *   PLAYER_LAYOUT_AURA    (8)  - Blurred art + circular cover + Now Playing pill + left vol bar + 3-tab bar
 *   PLAYER_LAYOUT_HALO    (9)  - OLED black + circular cover inside lv_arc + Next Up
 *   PLAYER_LAYOUT_CDWAVE  (10) - Circular CD disc w/ spindle hole + waveform + -10s/+10s
 *   PLAYER_LAYOUT_GALLERY (11) - Edge-to-edge art w/ overlay controls + clean footer bar
 *   PLAYER_LAYOUT_PUNCH   (12) - Editorial high-contrast black + metrics + waveform + next bar
 */

typedef struct {
	void (*on_seek_frac)(double frac);
	void (*on_open_queue)(void);
	void (*on_toggle_lyrics)(void);
	void (*on_open_details)(void);
	void (*on_skip_delta)(double delta_secs);
	void (*on_pick_layout)(int layout_id);
	void (*on_toggle_aura_mode)(void);
} v3layouts_cb_t;

typedef struct {
	lv_obj_t *sheet;
	lv_obj_t *cover_panel;
	lv_obj_t *cover_art_group;
	lv_obj_t *player_menu;
	v3layouts_cb_t cb;

	/* Quick theme button on player sheet (top-right) */
	lv_obj_t *theme_btn;
	lv_obj_t *theme_btn_icon;

	/* Live theme picker overlay */
	lv_obj_t *picker_overlay;
	lv_obj_t *picker_list;
	lv_obj_t *picker_rows[13];
	lv_obj_t *picker_checks[13];
	int active_layout;

	/* Aura Circle (8) — Prime Design (Light & Dark) */
	lv_obj_t *aura_ring;
	lv_obj_t *aura_fade;
	lv_obj_t *aura_now_pill;
	lv_obj_t *aura_now_lbl;
	lv_obj_t *aura_mode_btn;
	lv_obj_t *aura_mode_dot;
	lv_obj_t *aura_vol_bar;
	lv_obj_t *aura_vol_knob;
	lv_obj_t *aura_vol_wave1;
	lv_obj_t *aura_vol_wave2;
	lv_obj_t *aura_wave_top;
	lv_obj_t *aura_wave_bot;
	lv_obj_t *aura_bar;
	lv_obj_t *aura_tab_queue;
	lv_obj_t *aura_tab_lyrics;
	lv_obj_t *aura_tab_details;
	bool aura_light;

	/* Halo Arc (9) */
	lv_obj_t *halo_arc;
	lv_obj_t *halo_time_lbl;
	lv_obj_t *halo_next_bar;
	lv_obj_t *halo_next_hdr;
	lv_obj_t *halo_next_title;
	bool halo_dragging;

	/* CD Wave (10) */
	lv_obj_t *cd_hole_outer;
	lv_obj_t *cd_hole_inner;
	lv_obj_t *cd_rew10_btn;
	lv_obj_t *cd_fwd10_btn;

	/* Gallery Card (11) */
	lv_obj_t *gal_scrim;
	lv_obj_t *gal_footer;
	lv_obj_t *gal_clock;

	/* Editorial / Punch (12) */
	lv_obj_t *punch_top_sub;
	lv_obj_t *punch_top_album;
	lv_obj_t *punch_metrics;
	lv_obj_t *punch_track_hdr;
	lv_obj_t *punch_track_val;
	lv_obj_t *punch_left_hdr;
	lv_obj_t *punch_left_val;
	lv_obj_t *punch_next_bar;
	lv_obj_t *punch_next_badge;
	lv_obj_t *punch_next_hdr;
	lv_obj_t *punch_next_title;
	lv_obj_t *punch_view_all;

	/* Active flags */
	bool aura_up;
	bool halo_up;
	bool cdwave_up;
	bool gallery_up;
	bool punch_up;
} v3layouts_t;

void v3layouts_build(v3layouts_t *v, lv_obj_t *sheet, lv_obj_t *cover_panel,
					 lv_obj_t *cover_art_group, lv_obj_t *player_menu,
					 const v3layouts_cb_t *cb);

void v3layouts_hide_all(v3layouts_t *v);
bool v3layouts_any_up(const v3layouts_t *v);

void v3layouts_apply_theme(v3layouts_t *v, int active_layout);
void v3layouts_set_aura_light(v3layouts_t *v, bool light);
void v3layouts_set_theme_btn_visible(v3layouts_t *v, bool visible);
void v3layouts_place_theme_btn(v3layouts_t *v, int active_layout, bool visible);

void v3layouts_open_picker(v3layouts_t *v, int active_layout);
void v3layouts_close_picker(v3layouts_t *v);
bool v3layouts_picker_is_open(const v3layouts_t *v);

void v3layouts_set_next_track(v3layouts_t *v, const char *title);
void v3layouts_update_progress(v3layouts_t *v, int value_0_1000,
							   const char *elapsed, const char *total);

void v3layouts_place_aura(v3layouts_t *v, int w, int h, int art_y, int art_side);
void v3layouts_place_halo(v3layouts_t *v, int w, int h, int art_y, int art_side);
void v3layouts_place_cdwave(v3layouts_t *v, int w, int h, int art_y, int art_side);
void v3layouts_place_gallery(v3layouts_t *v, int w, int h, int footer_h);
void v3layouts_place_punch(v3layouts_t *v, int w, int h, int art_y, int art_side);
void v3layouts_update_punch_meta(v3layouts_t *v, const char *album, int pos, int count,
								 const char *remain_str);

#endif /* V3PLAYERLAYOUTS_H */
