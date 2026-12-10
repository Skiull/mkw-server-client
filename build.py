#!/usr/bin/env python3


import argparse
import glob
import io
import os
import platform
import subprocess
import sys
import tempfile

from vendor.ninja_syntax import Writer


try:
    import json5
    del json5
except ModuleNotFoundError:
    raise SystemExit("Error: pyjson5 not found. Please install it with `python -m pip install json5`")

if sys.version_info < (3, 10):
    raise SystemExit("Error: Python 3.10 or newer is required")

if platform.python_implementation() == "PyPy":
    print("Warning: PyPy may be slower, due to spawning many Python processes")

our_argv = []
ninja_argv = []
found_seperator = False
for arg in sys.argv[1:]:
    if found_seperator:
        ninja_argv.append(arg)
    elif arg == "--":
        found_seperator = True
    else:
        our_argv.append(arg)

parser = argparse.ArgumentParser()
parser.add_argument("--dry", action="store_true")
parser.add_argument("--ci", action="store_true")
parser.add_argument("--debug", action="store_true")
parser.add_argument("--local_mkw_server", action="store_true")
parser.add_argument("--test_mkw_server", action="store_true")
parser.add_argument("--mkw_server_ip", help="Self-hosted server's public IPv4. Uses <hex ip>.nip.io as the domain. Implies --local_mkw_server's payload key.")
parser.add_argument("--test_fake_game_hash", help="LOGIN,INROOM hex game hashes to report instead of the real ones. Test builds only: for checking mkw-server's game hash challenges.")
parser.add_argument("--test_cheats", help="Gecko code text file to build into the client. Test builds only: for checking mkw-server's anti-cheat.")
parser.add_argument("--asm", action="store_true", help="Generate assembly files (.s) alongside object files")
parser.add_argument("--replay", action="store_true")
args = parser.parse_args(our_argv)

out_buf = io.StringIO()
n = Writer(out_buf)

n.variable('ninja_required_version', '1.3')
n.newline()

n.variable('builddir', 'build')
n.variable('outdir', 'out')
n.newline()

n.variable('merge', os.path.join('.', 'merge.py'))
n.variable('wuj5', os.path.join('vendor', 'wuj5', 'wuj5.py'))
n.newline()

n.rule(
    'merge',
    command = f'{sys.executable} $merge $in -o $out',
    description = 'MERGE $out',
)
n.newline()

n.rule(
    'wuj5',
    command = f'{sys.executable} $wuj5 encode $in -o $out',
    description = 'WUJ5 $out',
)
n.newline()

n.rule(
    'cp',
    command = 'cp $in $out',
    description = 'CP $out',
)
n.newline()

n.rule(
    'arc',
    command = f'{sys.executable} $wuj5 encode $arcin -o $out --retained $in $args',
    description = 'ARC $out',
)
n.newline()

thumbnail_in_files = sorted(glob.glob("thumbnails/*.jpg"))
for in_file in thumbnail_in_files:
    out_file = os.path.join('$builddir', 'contents.arc.d', in_file)
    n.build(
        out_file,
        'cp',
        in_file,
    )

LANGUAGES = [
    'E', # English (PAL)
    'F', # French (PAL)
    'G', # German
    'I', # Italian
    'J', # Japanese
    'K', # Korean
    'M', # Spanish (NTSC)
    'Q', # French (NTSC)
    'S', # Spanish (PAL)
    'U', # English (NTSC)
    'N', # Dutch
]

HUD_LANGUAGES = {
    'E': 'E',
    'F': 'F',
    'G': 'G',
    'I': 'I',
    'J': 'E',
    'K': 'E',
    'M': 'S',
    'Q': 'F',
    'S': 'S',
    'U': 'E',
    'N': 'N',
}

pack_select_assets = [
    os.path.join('bg', 'blyt', 'obi_bottom.brlyt.json5'),
    os.path.join('bg', 'blyt', 'obi_bottom_message.brlyt.json5'),
    os.path.join('button', 'anim', 'course_select_button_free.brlan.json5'),
    os.path.join('button', 'anim', 'course_select_button_free_to_select.brlan.json5'),
    os.path.join('button', 'anim', 'course_select_button_select.brlan.json5'),
    os.path.join('button', 'anim', 'course_select_button_select_to_free.brlan.json5'),
    os.path.join('button', 'blyt', 'course_select_button.brlyt.json5'),
    os.path.join('button', 'blyt', 'course_select_scroll_bar.brlyt.json5'),
    os.path.join('button', 'ctrl', 'CourseSelectArrowLeft.brctr.json5'),
    os.path.join('button', 'ctrl', 'CourseSelectArrowRight.brctr.json5'),
    os.path.join('button', 'ctrl', 'CourseSelectButton.brctr.json5'),
    os.path.join('button', 'ctrl', 'CourseSelectScrollBar.brctr.json5'),
    os.path.join('button', 'timg', 'tt_hatena_64x64.tpl'),
    os.path.join('button', 'blyt', 'pack_select_button.brlyt.json5'),
    os.path.join('button', 'ctrl', 'PackSelectButton.brctr.json5'),
    os.path.join('button', 'blyt', 'common_w129_movie_button_single_top_no_mr.brlyt.json5'),
    os.path.join('button', 'ctrl', 'SingleTopNoMR.brctr.json5'),
    os.path.join('control', 'ctrl', 'CourseSelectPageNum.brctr.json5'),
    os.path.join('control', 'ctrl', 'TimeAttackGhostListPageNum.brctr.json5'),
]

asset_in_files = {
    os.path.join('Scene', 'UI', 'CrashSP.arc.lzma'): sorted(glob.glob("fatal/**/*.*", root_dir="assets", recursive=True)),
    # Offline battle awards (mkw-sp), loaded instead of AwardSP by MultiDvdArchive::load so the
    # GP and VS awards keep the vanilla layouts.
    os.path.join('Scene', 'UI', 'AwardBT.arc.lzma'): sorted(glob.glob("award/**/*.json5", root_dir="assets", recursive=True)),
    # Offline battle only (see MultiDvdArchive::load): balloons colored per player or team
    os.path.join('Race', 'CommonBT.arc.lzma'): [
        os.path.join('balloon.brres'),
    ],
    os.path.join('Scene', 'UI', 'MenuSingleSP.arc.lzma'): [
        # Explanation text with 2 lines
        os.path.join('bg', 'blyt', 'obi_bottom.brlyt.json5'),
        os.path.join('bg', 'blyt', 'obi_bottom_message.brlyt.json5'),
        os.path.join('bg', 'timg', 'tt_obi_bottom_curve_000.tpl'),
        os.path.join('bg', 'timg', 'tt_obi_bottom_right_000.tpl'),
        # Pack/Course Select
        *pack_select_assets,
        # Ghost list
        os.path.join('button', 'ctrl', 'SettingsButton.brctr.json5'),
        os.path.join('button', 'blyt', 'common_w203_launch_button_half.brlyt.json5'),
        os.path.join('button', 'ctrl', 'TimeAttackGhostListArrowLeft.brctr.json5'),
        os.path.join('button', 'ctrl', 'TimeAttackGhostListArrowRight.brctr.json5'),
        os.path.join('button', 'ctrl', 'TimeAttackGhostList.brctr.json5'),
        os.path.join('button', 'ctrl', 'TimeAttackGhostListHalf.brctr.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_active_off.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_active_off_to_on.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_active_on.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_free_to_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_light_01_ok.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_light_01_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_light_02_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_light_02_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w200_ghost_button_select_to_free.brlan.json5'),
        os.path.join('control', 'anim', 'friend_room_comment_container_center_to_right.brlan.json5'),
        os.path.join('control', 'anim', 'friend_room_comment_container_hide.brlan.json5'),
        os.path.join('control', 'anim', 'friend_room_comment_container_left_to_center.brlan.json5'),
        os.path.join('control', 'anim', 'friend_room_comment_container_show.brlan.json5'),
        os.path.join('control', 'blyt', 'common_w200_ghost_button.brlyt.json5'),
        os.path.join('control', 'blyt', 'ghost_container.brlyt.json5'),
        os.path.join('control', 'ctrl', 'GhostSelectBase.brctr.json5'),
        os.path.join('control', 'ctrl', 'GhostSelectOption.brctr.json5'),
        os.path.join('message_window', 'ctrl', 'TimeAttackGhostListMessageWindowHalf.brctr.json5'),
        # Settings (Single section creates MenuSettings; needs these in MenuSingleSP)
        os.path.join('control', 'anim', 'common_w201_setting_menu_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_free_to_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_select_to_free.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy0_loop.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy0_onetime.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy1_loop.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy1_onetime.brlan.json5'),
        os.path.join('control', 'blyt', 'common_w201_setting_menu.brlyt.json5'),
        os.path.join('control', 'blyt', 'gr_area_select_menu.brlyt.json5'),
        os.path.join('control', 'ctrl', 'CategoryUpDownBase.brctr.json5'),
        os.path.join('control', 'ctrl', 'CategoryUpDownButtonL.brctr.json5'),
        os.path.join('control', 'ctrl', 'CategoryUpDownButtonR.brctr.json5'),
        os.path.join('control', 'ctrl', 'SettingUpDownBase.brctr.json5'),
        os.path.join('control', 'ctrl', 'SettingUpDownButtonL.brctr.json5'),
        os.path.join('control', 'ctrl', 'SettingUpDownButtonR.brctr.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_free_to_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_fuchi_check_loop.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_select_to_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_center_to_right.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_hide.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_left_to_center.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_01_ok.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_01_stop.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_02_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_02_stop.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_stop.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_free_to_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_select_to_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_text_center_to_right.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_text_hide.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_text_left_to_center.brlan.json5'),
        os.path.join('ranking', 'blyt', 'area_select_window.brlyt.json5'),
        os.path.join('ranking', 'blyt', 'area_select_window_text.brlyt.json5'),
        os.path.join('ranking', 'blyt', 'category_window.brlyt.json5'),
        os.path.join('ranking', 'blyt', 'category_window_text.brlyt.json5'),
        os.path.join('ranking', 'ctrl', 'CategoryUpDownText.brctr.json5'),
        os.path.join('ranking', 'ctrl', 'CategoryUpDownValue.brctr.json5'),
        os.path.join('ranking', 'ctrl', 'SettingUpDownText.brctr.json5'),
        os.path.join('ranking', 'ctrl', 'SettingUpDownValue.brctr.json5'),
        os.path.join('ranking', 'timg', 'tt_pattern_chek_alpha_nasi_32x32.tpl'),
        os.path.join('ranking', 'timg', 'tt_pattern_chek_bokashi_32x32.tpl'),
    ],
    os.path.join('Scene', 'UI', 'GlobeSP.arc.lzma'): [
        # Settings
        os.path.join('button', 'ctrl', 'SettingsButton.brctr.json5'),
        os.path.join('button', 'ctrl', 'ReplaysButton.brctr.json5'),
        os.path.join('button', 'ctrl', 'LeaderboardButton.brctr.json5'),
        os.path.join('globe', 'blyt', 'leaderboard_row.brlyt.json5'),
        os.path.join('globe', 'ctrl', 'LeaderboardRow.brctr.json5'),
        os.path.join('globe', 'blyt', 'lounge_row.brlyt.json5'),
        os.path.join('globe', 'ctrl', 'LoungeRow.brctr.json5'),
        os.path.join('globe', 'timg', 'tt_mario_64x64.tpl'),
        os.path.join('globe', 'timg', 'tt_pattern_chek_32x32_alpha.tpl'),
        os.path.join('globe', 'timg', 'tt_pattern_chek_bokashi_32x32.tpl'),
        os.path.join('globe', 'timg', 'ctrl_whl.tpl'),
        os.path.join('globe', 'timg', 'ctrl_nun.tpl'),
        os.path.join('globe', 'timg', 'ctrl_cla.tpl'),
        os.path.join('globe', 'timg', 'ctrl_ccp.tpl'),
        os.path.join('globe', 'timg', 'ctrl_gc.tpl'),
        os.path.join('globe', 'timg', 'rank_iron.tpl'),
        os.path.join('globe', 'timg', 'rank_copper.tpl'),
        os.path.join('globe', 'timg', 'rank_bronze.tpl'),
        os.path.join('globe', 'timg', 'rank_silver.tpl'),
        os.path.join('globe', 'timg', 'rank_gold.tpl'),
        os.path.join('globe', 'timg', 'rank_platinum.tpl'),
        os.path.join('globe', 'timg', 'rank_emerald.tpl'),
        os.path.join('globe', 'timg', 'rank_ruby.tpl'),
        os.path.join('globe', 'timg', 'rank_diamond.tpl'),
        os.path.join('globe', 'timg', 'rank_pearl.tpl'),
        os.path.join('globe', 'timg', 'rank_master.tpl'),
        os.path.join('globe', 'timg', 'rank_grandmaster.tpl'),
        os.path.join('bg', 'blyt', 'race_obi_bottom_message.brlyt.json5'),
        os.path.join('bg', 'ctrl', 'ObiInstructionTextPopup.brctr.json5'),
        os.path.join('control', 'anim', 'common_w023_rule_menu_text_light_02_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w023_rule_menu_text_light_02_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_chara_light_01_ok.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_chara_light_01_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_chara_light_02_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_chara_light_02_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_free_to_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_fuchi_check_loop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_select_to_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_chara_light_01_ok.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_chara_light_01_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_chara_light_02_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_chara_light_02_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_free_to_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_fuchi_check_loop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_select_to_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_free_to_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_select_to_free.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy0_loop.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy0_onetime.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy1_loop.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy1_onetime.brlan.json5'),
        os.path.join('control', 'blyt', 'common_w134_rule_rap_yaji_l.brlyt.json5'),
        os.path.join('control', 'blyt', 'common_w135_rule_rap_yaji_r.brlyt.json5'),
        os.path.join('control', 'blyt', 'common_w201_setting_menu.brlyt.json5'),
        os.path.join('control', 'blyt', 'gr_area_select_menu.brlyt.json5'),
        os.path.join('control', 'ctrl', 'CategoryUpDownBase.brctr.json5'),
        os.path.join('control', 'ctrl', 'CategoryUpDownButtonL.brctr.json5'),
        os.path.join('control', 'ctrl', 'CategoryUpDownButtonR.brctr.json5'),
        os.path.join('control', 'ctrl', 'SettingUpDownBase.brctr.json5'),
        os.path.join('control', 'ctrl', 'SettingUpDownButtonL.brctr.json5'),
        os.path.join('control', 'ctrl', 'SettingUpDownButtonR.brctr.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_free_to_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_fuchi_check_loop.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_select_to_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_center_to_right.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_hide.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_left_to_center.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_01_ok.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_01_stop.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_02_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_02_stop.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_stop.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_free_to_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_select_to_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_text_center_to_right.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_text_hide.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_text_left_to_center.brlan.json5'),
        os.path.join('ranking', 'blyt', 'area_select_window.brlyt.json5'),
        os.path.join('ranking', 'blyt', 'area_select_window_text.brlyt.json5'),
        os.path.join('ranking', 'blyt', 'category_window.brlyt.json5'),
        os.path.join('ranking', 'blyt', 'category_window_text.brlyt.json5'),
        os.path.join('ranking', 'ctrl', 'CategoryUpDownText.brctr.json5'),
        os.path.join('ranking', 'ctrl', 'CategoryUpDownValue.brctr.json5'),
        os.path.join('ranking', 'ctrl', 'SettingUpDownText.brctr.json5'),
        os.path.join('ranking', 'ctrl', 'SettingUpDownValue.brctr.json5'),
        os.path.join('ranking', 'timg', 'tt_pattern_chek_alpha_nasi_32x32.tpl'),
        os.path.join('ranking', 'timg', 'tt_pattern_chek_bokashi_32x32.tpl'),
    ],
    os.path.join('Scene', 'UI', 'TitleSP.arc.lzma'): [
        # MKW-SP 0.1.12 title screen (Service Pack logo + alt backgrounds)
        os.path.join('bg', 'blyt', 'obi_bottom.brlyt.json5'),
        os.path.join('bg', 'blyt', 'obi_bottom_message.brlyt.json5'),
        os.path.join('bg', 'timg', 'tt_obi_bottom_curve_000.tpl'),
        os.path.join('bg', 'timg', 'tt_obi_bottom_right_000.tpl'),
        os.path.join('button', 'blyt', 'common_w076_license_icon_center.brlyt.json5'),
        os.path.join('button', 'ctrl', 'LicenseSelect.brctr.json5'),
        os.path.join('button', 'timg', 'tt_license_icon_004.tpl'),
        os.path.join('button', 'ctrl', 'TopMenuChannelWakuNoOnline.brctr.json5'),
        os.path.join('button', 'ctrl', 'TopMenuWifiWaku.brctr.json5'),
        os.path.join('title', 'timg', 'tt_title_screen_koopa.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_koopa_bokeboke.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_luigi.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_luigi_bokeboke.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_mario.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_mario_bokeboke.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_mario0.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_mario0_bokeboke.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_mario2.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_mario2_bokeboke.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_peachi.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_peachi_bokeboke.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_title_rogo_r_only.tpl'),
        os.path.join('title', 'timg', 'tt_title_screen_title_rogo_bokeboke.tpl'),
        os.path.join('title', 'blyt', 'title.brlyt.json5'),
        os.path.join('title', 'blyt', 'title_boke.brlyt.json5'),
        os.path.join('title', 'blyt', 'title_image_common.brlyt.json5'),
    ],
    os.path.join('Scene', 'UI', 'RaceSP.arc.lzma'): [
        # Pause menu buttons (Settings, save states) and the Settings page in races
        os.path.join('button', 'ctrl', 'PauseMenuTimeAttackSP.brctr.json5'),
        os.path.join('button', 'ctrl', 'PauseMenuTimeAttackSPNoSS.brctr.json5'),
        os.path.join('button', 'ctrl', 'PauseMenuTimeAttackSPSeg.brctr.json5'),
        os.path.join('button', 'ctrl', 'PauseMenuVSSP.brctr.json5'),
        os.path.join('button', 'ctrl', 'PauseMenuGhostWatchSP.brctr.json5'),
        os.path.join('button', 'ctrl', 'PauseMenuReplayTASP.brctr.json5'),
        os.path.join('bg', 'ctrl', 'RaceObiInstructionText.brctr.json5'),
        # Our own arrow texture: Race.szs has none for the settings arrows
        os.path.join('control', 'timg', 'tt_yajirushi_type1.tpl'),
        os.path.join('bg', 'blyt', 'race_obi_bottom_message.brlyt.json5'),
        os.path.join('control', 'anim', 'common_w023_rule_menu_text_light_02_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w023_rule_menu_text_light_02_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_chara_light_01_ok.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_chara_light_01_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_chara_light_02_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_chara_light_02_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_free_to_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_fuchi_check_loop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w134_rule_rap_yaji_l_select_to_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_chara_light_01_ok.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_chara_light_01_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_chara_light_02_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_chara_light_02_stop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_free_to_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_fuchi_check_loop.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w135_rule_rap_yaji_r_select_to_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_free.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_free_to_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_select.brlan.json5'),
        os.path.join('control', 'anim', 'common_w201_setting_menu_select_to_free.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy0_loop.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy0_onetime.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy1_loop.brlan.json5'),
        os.path.join('control', 'anim', 'gr_area_select_menu_dummy1_onetime.brlan.json5'),
        os.path.join('control', 'blyt', 'common_w134_rule_rap_yaji_l.brlyt.json5'),
        os.path.join('control', 'blyt', 'common_w135_rule_rap_yaji_r.brlyt.json5'),
        os.path.join('control', 'blyt', 'common_w201_setting_menu.brlyt.json5'),
        os.path.join('control', 'blyt', 'gr_area_select_menu.brlyt.json5'),
        os.path.join('control', 'ctrl', 'CategoryUpDownBase.brctr.json5'),
        os.path.join('control', 'ctrl', 'CategoryUpDownButtonL.brctr.json5'),
        os.path.join('control', 'ctrl', 'CategoryUpDownButtonR.brctr.json5'),
        os.path.join('control', 'ctrl', 'SettingUpDownBase.brctr.json5'),
        os.path.join('control', 'ctrl', 'SettingUpDownButtonL.brctr.json5'),
        os.path.join('control', 'ctrl', 'SettingUpDownButtonR.brctr.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_free_to_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_fuchi_check_loop.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_select_to_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_center_to_right.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_hide.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_left_to_center.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_01_ok.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_01_stop.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_02_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_light_02_stop.brlan.json5'),
        os.path.join('ranking', 'anim', 'area_select_window_text_text_stop.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_free_to_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_select.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_select_to_free.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_text_center_to_right.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_text_hide.brlan.json5'),
        os.path.join('ranking', 'anim', 'category_window_text_text_left_to_center.brlan.json5'),
        os.path.join('ranking', 'blyt', 'area_select_window.brlyt.json5'),
        os.path.join('ranking', 'blyt', 'area_select_window_text.brlyt.json5'),
        os.path.join('ranking', 'blyt', 'category_window.brlyt.json5'),
        os.path.join('ranking', 'blyt', 'category_window_text.brlyt.json5'),
        os.path.join('ranking', 'ctrl', 'CategoryUpDownText.brctr.json5'),
        os.path.join('ranking', 'ctrl', 'CategoryUpDownValue.brctr.json5'),
        os.path.join('ranking', 'ctrl', 'SettingUpDownText.brctr.json5'),
        os.path.join('ranking', 'ctrl', 'SettingUpDownValue.brctr.json5'),
        os.path.join('ranking', 'timg', 'tt_pattern_chek_alpha_nasi_32x32.tpl'),
        os.path.join('ranking', 'timg', 'tt_pattern_chek_bokashi_32x32.tpl'),
        os.path.join('game_image', 'anim', 'game_image_ping_texture_pattern_0_9.brlan.json5'),
        os.path.join('game_image', 'blyt', 'game_image_ping.brlyt.json5'),
        os.path.join('game_image', 'blyt', 'chara_name.brlyt.json5'),
        os.path.join('result', 'blyt', 'position_12players.brlyt.json5'),
        os.path.join('result', 'timg', 'rank_iron.tpl'),
        os.path.join('result', 'timg', 'rank_copper.tpl'),
        os.path.join('result', 'timg', 'rank_bronze.tpl'),
        os.path.join('result', 'timg', 'rank_silver.tpl'),
        os.path.join('result', 'timg', 'rank_gold.tpl'),
        os.path.join('result', 'timg', 'rank_platinum.tpl'),
        os.path.join('result', 'timg', 'rank_emerald.tpl'),
        os.path.join('result', 'timg', 'rank_ruby.tpl'),
        os.path.join('result', 'timg', 'rank_diamond.tpl'),
        os.path.join('result', 'timg', 'rank_pearl.tpl'),
        os.path.join('result', 'timg', 'rank_master.tpl'),
        os.path.join('result', 'timg', 'rank_grandmaster.tpl'),
        os.path.join('game_image', 'timg', 'rank_iron.tpl'),
        os.path.join('game_image', 'timg', 'rank_copper.tpl'),
        os.path.join('game_image', 'timg', 'rank_bronze.tpl'),
        os.path.join('game_image', 'timg', 'rank_silver.tpl'),
        os.path.join('game_image', 'timg', 'rank_gold.tpl'),
        os.path.join('game_image', 'timg', 'rank_platinum.tpl'),
        os.path.join('game_image', 'timg', 'rank_emerald.tpl'),
        os.path.join('game_image', 'timg', 'rank_ruby.tpl'),
        os.path.join('game_image', 'timg', 'rank_diamond.tpl'),
        os.path.join('game_image', 'timg', 'rank_pearl.tpl'),
        os.path.join('game_image', 'timg', 'rank_master.tpl'),
        os.path.join('game_image', 'timg', 'rank_grandmaster.tpl'),
        os.path.join('game_image', 'ctrl', 'ping_number.brctr.json5'),
        os.path.join('game_image', 'timg', 'tt_d_number_3d_minus.tpl'),
        os.path.join('game_image', 'timg', 'tt_d_number_3d_none.tpl'),
        # Input display, speedometer and the lap counter that moves for it (mkw-sp)
        os.path.join('game_image', 'anim', 'game_image_lap_position.brlan.json5'),
        os.path.join('game_image', 'anim', 'game_image_speed_texture_pattern_0_9.brlan.json5'),
        os.path.join('game_image', 'blyt', 'game_image_lap.brlyt.json5'),
        os.path.join('game_image', 'blyt', 'game_image_speed.brlyt.json5'),
        os.path.join('game_image', 'blyt', 'InputDisplay.brlyt.json5'),
        os.path.join('game_image', 'ctrl', 'InputDisplay.brctr.json5'),
        os.path.join('game_image', 'ctrl', 'lap_number.brctr.json5'),
        os.path.join('game_image', 'ctrl', 'speed_number.brctr.json5'),
        os.path.join('game_image', 'blyt', 'segment_timer.brlyt.json5'),
        os.path.join('game_image', 'ctrl', 'segment_timer.brctr.json5'),
        os.path.join('game_image', 'timg', 'basic_accel_off.tpl'),
        os.path.join('game_image', 'timg', 'basic_accel_on.tpl'),
        os.path.join('game_image', 'timg', 'basic_cstick_bg.tpl'),
        os.path.join('game_image', 'timg', 'basic_cstick_center.tpl'),
        os.path.join('game_image', 'timg', 'basic_dpad_down.tpl'),
        os.path.join('game_image', 'timg', 'basic_dpad_left.tpl'),
        os.path.join('game_image', 'timg', 'basic_dpad_off.tpl'),
        os.path.join('game_image', 'timg', 'basic_dpad_right.tpl'),
        os.path.join('game_image', 'timg', 'basic_dpad_up.tpl'),
        os.path.join('game_image', 'timg', 'basic_trigger_bd_off.tpl'),
        os.path.join('game_image', 'timg', 'basic_trigger_bd_on.tpl'),
        os.path.join('game_image', 'timg', 'basic_trigger_l_off.tpl'),
        os.path.join('game_image', 'timg', 'basic_trigger_l_on.tpl'),
        os.path.join('game_image', 'timg', 'basic_trigger_r_off.tpl'),
        os.path.join('game_image', 'timg', 'basic_trigger_r_on.tpl'),
        # Offline battle score (mkw-sp), renamed so online battle keeps the vanilla layouts
        os.path.join('game_image', 'anim', 'battle_total_point_sp_off.brlan.json5'),
        os.path.join('game_image', 'anim', 'battle_total_point_sp_on.brlan.json5'),
        os.path.join('game_image', 'anim', 'battle_total_point_sp_stop.brlan.json5'),
        os.path.join('game_image', 'blyt', 'battle_point_set_position_sp.brlyt.json5'),
        os.path.join('game_image', 'blyt', 'battle_point_sp.brlyt.json5'),
        os.path.join('game_image', 'blyt', 'battle_total_point_sp.brlyt.json5'),
        os.path.join('game_image', 'ctrl', 'BattleAddPointSP.brctr.json5'),
        os.path.join('game_image', 'ctrl', 'BattlePointSP.brctr.json5'),
        os.path.join('game_image', 'ctrl', 'BattleTotalPointSP.brctr.json5'),
        # Offline team battle totals (mkw-sp)
        os.path.join('result', 'anim', 'common_w204_result_team_position_sp.brlan.json5'),
        os.path.join('result', 'anim', 'team_point_position_sp.brlan.json5'),
        os.path.join('result', 'blyt', 'common_w204_team_sp.brlyt.json5'),
        os.path.join('result', 'blyt', 'team_point_sp.brlyt.json5'),
        os.path.join('result', 'ctrl', 'ResultTeamPointSP.brctr.json5'),
        os.path.join('result', 'ctrl', 'ResultTeamSP.brctr.json5'),
    ],
}

for language in LANGUAGES:
    hud_language = HUD_LANGUAGES[language]
    asset_in_files[os.path.join('Scene', 'UI', f'GlobeSP_{language}.arc.lzma')] = [
        os.path.join('message', f'Common_{language}.bmg.json5'),
        os.path.join('message', f'Menu_{language}.bmg.json5'),
    ]
    asset_in_files[os.path.join('Scene', 'UI', f'MenuSingleSP_{language}.arc.lzma')] = [
        os.path.join('message', f'Common_{language}.bmg.json5'),
        os.path.join('message', f'Menu_{language}.bmg.json5'),
    ]
    asset_in_files[os.path.join('Scene', 'UI', f'MenuMultiSP_{language}.arc.lzma')] = [
        os.path.join('message', f'Common_{language}.bmg.json5'),
        os.path.join('message', f'Menu_{language}.bmg.json5'),
    ]
    asset_in_files[os.path.join('Scene', 'UI', f'MenuOtherSP_{language}.arc.lzma')] = [
        os.path.join('message', f'Common_{language}.bmg.json5'),
        os.path.join('message', f'Menu_{language}.bmg.json5'),
    ]
    asset_in_files[os.path.join('Scene', 'UI', f'RaceSP_{language}.arc.lzma')] = [
        os.path.join("game_image", "timg", f'online_ping_{hud_language}.tpl'),
        os.path.join('game_image', 'timg', f'tt_speed_{hud_language}.tpl'),
        # Our messages (CommonSP) in races too, e.g. "LR" on the results screens.
        os.path.join('message', f'Common_{language}.bmg.json5'),
        os.path.join('message', f'Menu_{language}.bmg.json5'),
    ]
    asset_in_files[os.path.join('Scene', 'UI', f'AwardBT_{language}.arc.lzma')] = [
        os.path.join('message', f'Common_{language}.bmg.json5'),
        os.path.join('message', f'Menu_{language}.bmg.json5'),
        os.path.join('message', f'Race_{language}.bmg.json5'),
    ]
    asset_in_files[os.path.join('Scene', 'UI', f'TitleSP_{language}.arc.lzma')] = [
        os.path.join('message', f'Common_{language}.bmg.json5'),
        os.path.join('message', f'Menu_{language}.bmg.json5'),
    ]

asset_out_files = {target: [] for target in asset_in_files}
for target in asset_in_files:
    for in_file in asset_in_files[target]:
        base, ext = os.path.splitext(in_file)
        outext = {
            '.bin': '.bin',
            '.breff': '.breff',
            '.breft': '.breft',
            '.brfna': '.brfna',
            '.brfnt': '.brfnt',
            '.brlyt': '.brlyt',
            '.brres': '.brres',
            '.json5': '',
            '.tpl': '.tpl',
        }[ext]
        out_file = os.path.join('$builddir', 'Shared.arc.lzma.d', base + outext)
        basebase, baseext = os.path.splitext(base)
        out_files = [out_file for out_files in asset_out_files.values() for out_file in out_files]
        if baseext == '.bmg':
            merged_file = os.path.join('$builddir', 'merged', in_file)
            if out_file not in out_files:
                n.build(
                    merged_file,
                    'merge',
                    [
                        os.path.join('assets', in_file),
                        os.path.join('assets', basebase.rsplit('_', 1)[0] + 'SP_U.bmg.json5'),
                        os.path.join('assets', basebase.replace('_', 'SP_') + '.bmg.json5'),
                    ],
                    implicit = '$merge',
                )
                in_file = merged_file
        else:
            in_file = os.path.join('assets', in_file)
        if out_file not in out_files:
            rule = {
                '.bin': 'cp',
                '.breff': 'cp',
                '.breft': 'cp',
                '.brfna': 'cp',
                '.brfnt': 'cp',
                '.brlyt': 'cp',
                '.brres': 'cp',
                '.json5': 'wuj5',
                '.tpl': 'cp',
            }[ext]
            n.build(
                out_file,
                rule,
                in_file,
            )
        asset_out_files[target] += [out_file]
n.newline()

renamed = {}
for language in LANGUAGES:
    renamed[f'Common_{language}.bmg'] = 'Common.bmg'
    renamed[f'Menu_{language}.bmg'] = 'Menu.bmg'
    renamed[f'Race_{language}.bmg'] = 'Race.bmg'
for hud_language in HUD_LANGUAGES.values():
    renamed[f'online_ping_{hud_language}.tpl'] = 'online_ping.tpl'
    renamed[f'tt_speed_{hud_language}.tpl'] = 'tt_speed.tpl'

for target in asset_out_files:
    target_renamed = {}
    for out_file in asset_out_files[target]:
        out_file = os.path.basename(out_file)
        if out_file in renamed:
            target_renamed[out_file] = renamed[out_file]
    target_renamed = ' '.join([f'--renamed {src} {dst}' for src, dst in target_renamed.items()])
    n.build(
        os.path.join('$builddir', 'contents.arc.d', target),
        'arc',
        asset_out_files[target],
        variables = {
            'arcin': os.path.join('$builddir', 'Shared.arc.lzma.d'),
            'args': target_renamed,
        },
    )
    n.newline()

devkitppc = os.environ.get("DEVKITPPC")
if not devkitppc:
    raise SystemExit("DEVKITPPC environment variable not set")

n.variable('write', os.path.join('tools', 'write.py'))
n.variable('gcc', os.path.join(devkitppc, 'bin', 'powerpc-eabi-gcc'))
n.variable('compiler', os.path.join(devkitppc, 'bin', 'powerpc-eabi-gcc'))
n.variable('postprocess', 'postprocess.py')
n.variable('port', 'port.py')
n.variable('generate_symbol_map', 'generate_symbol_map.py')
n.variable('lzmac', 'lzmac.py')
n.variable('version', 'version.py')
n.variable('elf2dol', 'elf2dol.py')
n.newline()

n.rule(
    'write',
    command = f'{sys.executable} $write "$content" $out',
    description = 'WRITE $out',
)

common_Sflags = [
    '-isystem', 'include',
    '-isystem', 'payload',
    '-isystem', 'vendor',
]
profile_Sflags = {
    'DEBUG': [
        '-DSP_DEBUG'
    ],
    'TEST': [
        '-DSP_TEST'
    ],
    'RELEASE': [
        '-DSP_RELEASE'
    ],
    'CHANNEL': [
        '-DSP_CHANNEL'
    ],
}
common_cflags = [
    '-DREVOLUTION',
    '-fms-extensions',
    '-fno-asynchronous-unwind-tables',
    '-fshort-wchar',
    '-isystem', '.',
    '-isystem', 'include',
    '-isystem', 'payload',
    '-isystem', 'vendor',
    '-isystem', 'build',
    '-msdata=none',
    '-Wall',
    '-Wextra',
    '-Wno-packed-bitfield-compat',
]
common_ccflags = [
    '-DREVOLUTION',
    '-fno-asynchronous-unwind-tables',
    '-fno-exceptions',
    '-fno-rtti',
    '-fshort-wchar',
    '-isystem', '.',
    '-isystem', 'include',
    '-isystem', 'payload',
    '-isystem', 'vendor',
    '-isystem', 'build',
    '-msdata=none',
    '-std=c++23',
    '-Wall',
    '-Wextra',
    '-Wno-delete-non-virtual-dtor',
    '-Wno-packed-bitfield-compat',
    '-Wsuggest-override',
]

if args.ci:
    common_ccflags.append("-Werror")
    common_cflags.append("-Werror")
else:
    common_ccflags.append("-Werror=vla")
    common_cflags.extend((
        '-Werror=implicit-function-declaration',
        '-Werror=incompatible-pointer-types',
        '-Werror=vla',
    ))

target_cflags = {
    'stub': [
        '-DSP_STUB',
    ],
    'loader': [
        '-DSP_LOADER',
    ],
    'payload': [
        '-DSP_PAYLOAD',
    ],
}
profile_cflags = {
    'DEBUG': [
        '-g',
        '-DSP_DEBUG'
    ],
    'TEST': [
        '-DSP_TEST'
    ],
    'RELEASE': [
        '-DSP_RELEASE'
    ],
    'CHANNEL': [
        '-DSP_CHANNEL'
    ],
}

if args.debug:
    profile_Sflags['DEBUG'] += ['-DDEBUG']
    profile_cflags['DEBUG'] += ['-DDEBUG']
    common_cflags += ['-g', '-O0']
    common_ccflags += ['-g', '-O0']
# The payload sits below the MEM1 arena (OSSetMEM1ArenaLo(Payload_getEnd())), so its size comes
# straight out of the game heap; unoptimized it barely fits below the loader at 0x80b00000.
target_cflags['payload'].append('-Os')
if args.local_mkw_server:
    common_cflags.append("-DLOCAL_MKW_SERVER")
    common_ccflags.append("-DLOCAL_MKW_SERVER")
if args.mkw_server_ip:
    import ipaddress
    ip_hex = "%08x" % int(ipaddress.IPv4Address(args.mkw_server_ip))
    flags = ["-DLOCAL_MKW_SERVER", "-DMKW_SERVER_IP_HEX=" + ip_hex]
    common_cflags += flags
    common_ccflags += flags
if args.test_fake_game_hash:
    _login, _inroom = args.test_fake_game_hash.split(",")
    flags = ["-DTEST_FAKE_LOGIN_HASH=0x" + _login + "ull", "-DTEST_FAKE_INROOM_HASH=0x" + _inroom + "ull"]
    common_cflags += flags
    common_ccflags += flags
# Test cheat codes (empty unless --test_cheats): payload/sp/TestCheats.cc includes this.
os.makedirs("build", exist_ok=True)
_cheat_words = []
if args.test_cheats:
    import re
    for _line in open(args.test_cheats, encoding="utf-8"):
        _m = re.fullmatch(r"\s*([0-9A-Fa-f]{8})\s+([0-9A-Fa-f]{8})\s*", _line)
        if _m:
            _cheat_words += ["0x" + _m.group(1), "0x" + _m.group(2)]
_cheat_inc = "".join(w + ",\n" for w in _cheat_words)
_cheat_path = os.path.join("build", "TestCheatsCodes.inc")
if not os.path.exists(_cheat_path) or open(_cheat_path).read() != _cheat_inc:
    open(_cheat_path, "w").write(_cheat_inc)
# Build number reported to mkw-server (payload/sp/net/mkw_server/GameHash.cc): the commit
# time of HEAD, so every build of the same commit (boot.dol, channel, both regions) shares it
# and a later commit is always higher. The server only accepts the newest build it learned.
import subprocess
try:
    _build_id = int(subprocess.run(["git", "log", "-1", "--format=%ct"], capture_output=True,
            text=True, check=True).stdout.strip())
except (OSError, subprocess.CalledProcessError, ValueError):
    _build_id = 0
_build_inc = f"{_build_id}\n"
_build_path = os.path.join("build", "BuildId.inc")
if not os.path.exists(_build_path) or open(_build_path).read() != _build_inc:
    open(_build_path, "w").write(_build_inc)
if args.test_mkw_server:
    common_cflags.append("-DTEST_MKW_SERVER")
    common_ccflags.append("-DTEST_MKW_SERVER")
if args.replay:
    common_Sflags.append("-DREPLAY")
    common_cflags.append("-DREPLAY")
    common_ccflags.append("-DREPLAY")

common_ldflags = [
    '-nostdlib',
    '-Wl,-n',
]
if args.ci:
    common_ldflags.append('-Wl,--fatal-warnings')

n.rule(
    'S',
    command = '$gcc -MD -MT $out -MF $out.d $Sflags -c $in -o $out',
    depfile = '$out.d',
    deps = 'gcc',
    description = 'S $out',
)
n.newline()

n.rule(
    'incbin',
    command = '$gcc -DNAME=$name -DPATH=$path -c Incbin.S -o $out',
    description = 'INCBIN $out',
)
n.newline()

n.rule(
    'c',
    command = '$compiler -MD -MT $out -MF $out.d $cflags -c $in -o $out',
    depfile = '$out.d',
    deps = 'gcc',
    description = 'C $out',
)
n.newline()

n.rule(
    'cc',
    command = '$compiler -MD -MT $out -MF $out.d $ccflags -c $in -o $out',
    depfile = '$out.d',
    deps = 'gcc',
    description = 'CC $out',
)
n.newline()

n.rule(
    'c_asm',
    command = '$compiler $cflags -S $in -o $out',
    description = 'ASM $out',
)
n.newline()

n.rule(
    'cc_asm',
    command = '$compiler $ccflags -S $in -o $out',
    description = 'ASM $out',
)
n.newline()

n.rule(
    'postprocess',
    command = f'{sys.executable} $postprocess $region $in $out',
    description = 'POSTPROCESS $out'
)
n.newline()

n.rule(
    'port',
    command = f'{sys.executable} $port $region $in $out',
    description = 'PORT $out'
)
n.newline()

n.rule(
    'ld',
    command = '$gcc $ldflags $in -o $out',
    description = 'LD $out',
)
n.newline()

n.rule(
    'generate_symbol_map',
    command = f'{sys.executable} $generate_symbol_map $in $out',
    description = 'SMAP $out',
)
n.newline()

n.rule(
    'lzmac',
    command = f'{sys.executable} $lzmac $in $out',
    description = 'LZMA $out',
)
n.newline()

n.rule(
    'version',
    command = f'{sys.executable} $version $type $out',
    description = 'VERSION $out',
)
n.newline()

n.rule(
    'elf2dol',
    command = f'{sys.executable} $elf2dol $in $out',
    description = 'DOL $out',
)
n.newline()

code_in_files = {
    'payload': [
        os.path.join('common', 'Console.cc'),
        os.path.join('common', 'DCache.cc'),
        os.path.join('common', 'Font.c'),
        os.path.join('common', 'Font.cc'),
        os.path.join('common', 'TQuat.S'),
        os.path.join('common', 'TQuat.cc'),
        os.path.join('common', 'TVec3.S'),
        os.path.join('common', 'Strcpy.c'),
        os.path.join('common', 'TVec3.cc'),
        os.path.join('common', 'VI.cc'),
        os.path.join('vendor', 'arith64.c'),
        os.path.join('vendor', 'ff', 'diskio.c'),
        os.path.join('vendor', 'ff', 'ff.c'),
        os.path.join('vendor', 'ff', 'fftime.c'),
        os.path.join('vendor', 'ff', 'ffunicode.c'),
        os.path.join('vendor', 'lzma', 'LzmaDec.c'),
        os.path.join('vendor', 'sha256', 'sha256.c'),
        os.path.join('vendor', 'rsa', 'rsa.c'),
        os.path.join('vendor', 'tjpgd', 'tjpgd.c'),
        *sorted(glob.glob("payload/**/*.cc", recursive=True)),
        *sorted(glob.glob("payload/**/*.c", recursive=True)),
        *sorted(glob.glob("payload/**/*.S", recursive=True)),
    ],
    'loader': [
        os.path.join('common', 'Abort.c'),
        os.path.join('common', 'Clock.cc'),
        os.path.join('common', 'Console.cc'),
        os.path.join('common', 'DCache.cc'),
        os.path.join('common', 'Font.c'),
        os.path.join('common', 'Font.cc'),
        os.path.join('common', 'FS.cc'),
        os.path.join('common', 'ICache.cc'),
        os.path.join('common', 'IOS.cc'),
        os.path.join('common', 'Memcmp.c'),
        os.path.join('common', 'Memcpy.c'),
        os.path.join('common', 'Memset.c'),
        os.path.join('common', 'Strlcpy.c'),
        os.path.join('common', 'Strlen.c'),
        os.path.join('common', 'VI.cc'),
        os.path.join('vendor', 'sha1', 'sha1.c'),
        *sorted(glob.glob("loader/**/*.cc", recursive=True)),
        *sorted(glob.glob("loader/**/*.c", recursive=True)),
        *sorted(glob.glob("loader/**/*.S", recursive=True)),
    ],
    'stub': [
        # stub/Start.S already defines abort for GCC 15+ libstdc++ hardened checks.
        os.path.join('common', 'Clock.cc'),
        os.path.join('common', 'Console.cc'),
        os.path.join('common', 'DCache.cc'),
        os.path.join('common', 'Font.c'),
        os.path.join('common', 'Font.cc'),
        os.path.join('common', 'FS.cc'),
        os.path.join('common', 'ICache.cc'),
        os.path.join('common', 'IOS.cc'),
        os.path.join('common', 'Memcpy.c'),
        os.path.join('common', 'Memset.c'),
        os.path.join('common', 'Strlcpy.c'),
        os.path.join('common', 'Strlen.c'),
        os.path.join('common', 'VI.cc'),
        os.path.join('vendor', 'lzma', 'LzmaDec.c'),
        *sorted(glob.glob("stub/**/*.cc", recursive=True)),
        *sorted(glob.glob("stub/**/*.c", recursive=True)),
        *sorted(glob.glob("stub/**/*.S", recursive=True)),
    ],
}
code_out_files = {}
for profile in ['DEBUG', 'TEST', 'RELEASE', 'CHANNEL']:
    code_out_files[profile] = {target: [] for target in code_in_files}

for target in code_in_files:
    for in_file in code_in_files[target]:
        _, ext = os.path.splitext(in_file)
        for profile in ['DEBUG', 'TEST', 'RELEASE', 'CHANNEL']:
            if target == 'stub':
                suffix = profile[0] + '.o'
            elif profile == 'TEST' or profile == 'CHANNEL':
                continue
            else:
                suffix = '.o' if profile == 'RELEASE' else 'D.o'
            out_file = os.path.join('$builddir', target, in_file + suffix)
            code_out_files[profile][target] += [out_file]
            n.build(
                out_file,
                ext[1:],
                in_file,
                variables = {
                    'Sflags': ' '.join([
                        *common_Sflags,
                        *profile_Sflags[profile],
                    ]),
                    'cflags': ' '.join([
                        *common_cflags,
                        *target_cflags[target],
                        *profile_cflags[profile],
                    ]),
                    'ccflags': ' '.join([
                        *common_ccflags,
                        *target_cflags[target],
                        *profile_cflags[profile],
                    ]),
                },
            )
            # Generate assembly files if --asm flag is provided
            if args.asm and ext in ['.c', '.cc']:
                asm_out_file = os.path.join('$builddir', target, in_file + suffix.replace('.o', '.s'))
                rule_name = 'c_asm' if ext == '.c' else 'cc_asm'
                n.build(
                    asm_out_file,
                    rule_name,
                    in_file,
                    variables = {
                        'cflags': ' '.join([
                            *common_cflags,
                            *target_cflags[target],
                            *profile_cflags[profile],
                        ]),
                        'ccflags': ' '.join([
                            *common_ccflags,
                            *target_cflags[target],
                            *profile_cflags[profile],
                        ]),
                    },
                )
        n.newline()

for profile in ['DEBUG', 'RELEASE']:
    suffix = 'D' if profile == 'DEBUG' else ''
    n.build(
        os.path.join('$builddir', 'bin', f'payload{suffix}.o'),
        'ld',
        code_out_files[profile]['payload'],
        variables = {
            'ldflags': ' '.join([
                *common_ldflags,
                '-r',
            ]),
        },
    )
    n.newline()

for profile in ['DEBUG', 'RELEASE']:
    suffix = 'D' if profile == 'DEBUG' else ''
    n.build(
        [
            os.path.join('$builddir', 'bin', f'symbols{suffix}.txt'),
            os.path.join('$builddir', 'bin', f'Replacements{suffix}.c'),
        ],
        'postprocess',
        [
            os.path.join('$builddir', 'bin', f'payload{suffix}.o'),
            'symbols.txt',
        ],
        implicit = '$postprocess',
    )
    n.newline()

for region in ['P', 'E', 'J', 'K']:
    for profile in ['DEBUG', 'RELEASE']:
        suffix = 'D' if profile == 'DEBUG' else ''
        n.build(
            os.path.join('$builddir', 'scripts', f'RMC{region}{suffix}.ld'),
            'port',
            os.path.join('$builddir', 'bin', f'symbols{suffix}.txt'),
            variables = {
                'region': region,
            },
            implicit = '$port',
        )
        n.newline()

for profile in ['DEBUG', 'RELEASE']:
    suffix = 'D' if profile == 'DEBUG' else ''
    n.build(
        os.path.join('$builddir', 'bin', f'Replacements.c{suffix}.o'),
        'c',
        os.path.join('$builddir', 'bin', f'Replacements{suffix}.c'),
        variables = {
            'cflags': ' '.join([
                *common_cflags,
                *profile_cflags[profile],
            ]),
        },
    )
    n.newline()

for region in ['P', 'E', 'J', 'K']:
    for fmt in ['binary', 'elf32-powerpc']:
        for profile in ['DEBUG', 'RELEASE']:
            suffix = 'D' if profile == 'DEBUG' else ''
            extension = 'bin' if fmt == 'binary' else 'elf'
            base = {
                'P': '0x809C4FA0',
                'E': '0x809C5000',
                'J': '0x809C5000',
                'K': '0x809C5000',
            }[region]
            n.build(
                os.path.join('$builddir', 'bin', f'payload{region}{suffix}.{extension}'),
                'ld',
                [
                    os.path.join('$builddir', 'bin', f'payload{suffix}.o'),
                    os.path.join('$builddir', 'bin', f'Replacements.c{suffix}.o'),
                ],
                variables = {
                    'ldflags' : ' '.join([
                        *common_ldflags,
                        f'-Wl,--defsym,base={base}',
                        '-Wl,--entry=Payload_Run',
                        f'-Wl,--oformat,{fmt}',
                        '-Wl,-T,' + os.path.join('$builddir', 'scripts', f'RMC{region}{suffix}.ld'),
                    ]),
                },
                implicit = os.path.join('$builddir', 'scripts', f'RMC{region}{suffix}.ld'),
            )
            n.newline()

for region in ['P', 'E', 'J', 'K']:
    for profile in ['DEBUG', 'RELEASE']:
        suffix = 'D' if profile == 'DEBUG' else ''
        out_file = os.path.join('$builddir', 'loader', f'payload{region}{suffix}.o')
        n.build(
            out_file,
            'incbin',
            os.path.join('$builddir', 'bin', f'payload{region}{suffix}.bin'),
            variables = {
                'name': f'payload{region}',
                'path': '/'.join(['$builddir', 'bin', f'payload{region}{suffix}.bin']),
            },
            implicit = 'Incbin.S',
        )
        code_out_files[profile]['loader'] += [out_file]
n.newline()

loader_base = 0x80b00000

for fmt in ['binary', 'elf32-powerpc']:
    for profile in ['DEBUG', 'RELEASE']:
        suffix = 'D' if profile == 'DEBUG' else ''
        extension = 'bin' if fmt == 'binary' else 'elf'
        n.build(
            os.path.join('$builddir', 'bin', f'loader{suffix}.{extension}'),
            'ld',
            code_out_files[profile]['loader'],
            variables = {
                'ldflags' : ' '.join([
                    *common_ldflags,
                    f'-Wl,--defsym,base={loader_base}',
                    '-Wl,--entry=start',
                    f'-Wl,--oformat,{fmt}',
                    '-Wl,-T,' + os.path.join('common', 'RMC.ld'),
                ]),
            },
            implicit = os.path.join('common', 'RMC.ld'),
        )
        n.newline()

for region in ['P', 'E', 'J', 'K']:
    for profile in ['DEBUG', 'RELEASE']:
        suffix = 'D' if profile == 'DEBUG' else ''
        in_file = os.path.join('$builddir', 'bin', f'payload{region}{suffix}.elf')
        out_file = os.path.join('$builddir', 'bin', f'payload{region}{suffix}.SMAP')
        n.build(
            out_file,
            'generate_symbol_map',
            in_file,
        )
        n.newline()

for region in ['P', 'E', 'J', 'K']:
    for profile in ['DEBUG', 'RELEASE']:
        suffix = 'D' if profile == 'DEBUG' else ''
        in_file = os.path.join('$builddir', 'bin', f'payload{region}{suffix}.SMAP')
        out_file = os.path.join(
            '$builddir',
            'contents.arc.d',
            'bin',
            f'payload{region}{suffix}.SMAP.lzma'
        )
        n.build(
            out_file,
            'lzmac',
            in_file,
        )
        n.newline()

for profile in ['DEBUG', 'RELEASE']:
    suffix = 'D' if profile == 'DEBUG' else ''
    n.build(
        os.path.join('$builddir', 'contents.arc.d', 'bin', f'loader{suffix}.bin.lzma'),
        'lzmac',
        os.path.join('$builddir', 'bin', f'loader{suffix}.bin'),
    )

for profile in ['DEBUG', 'TEST', 'RELEASE']:
    suffix = profile[0]
    n.build(
        os.path.join('$builddir', 'contents.arc.d', 'bin', f'version{suffix}.bin'),
        'version',
        '$version',
        variables = {
            'type': profile.lower(),
        },
    )

n.build(
    os.path.join('$builddir', 'bin', 'stubC.elf'),
    'ld',
    code_out_files['CHANNEL']['stub'],
    variables = {
        'ldflags' : ' '.join([
            *common_ldflags,
            '-Wl,--defsym,base=0x80100000',
            '-Wl,--entry=start',
            '-Wl,-T,' + os.path.join('common', 'RMC.ld'),
        ]),
    },
    implicit = os.path.join('common', 'RMC.ld'),
)
n.newline()

n.build(
    os.path.join('$builddir', 'bin', 'stubC.dol'),
    'elf2dol',
    os.path.join('$builddir', 'bin', 'stubC.elf'),
    implicit = '$elf2dol',
)
n.newline()

n.build(
    os.path.join('$builddir', 'contents.arc.d', 'channel', 'boot.dol.lzma'),
    'lzmac',
    os.path.join('$builddir', 'bin', 'stubC.dol'),
)
n.newline()

for profile in ['DEBUG', 'TEST', 'RELEASE']:
    in_suffix = 'D' if profile == 'DEBUG' else ''
    out_suffix = profile[0]
    in_paths = [
        *[os.path.join('$builddir', 'contents.arc.d', target) for target in thumbnail_in_files],
        *[os.path.join('$builddir', 'contents.arc.d', target) for target in asset_out_files],
        os.path.join('$builddir', 'contents.arc.d', 'bin', f'payloadP{in_suffix}.SMAP.lzma'),
        os.path.join('$builddir', 'contents.arc.d', 'bin', f'payloadE{in_suffix}.SMAP.lzma'),
        os.path.join('$builddir', 'contents.arc.d', 'bin', f'payloadJ{in_suffix}.SMAP.lzma'),
        os.path.join('$builddir', 'contents.arc.d', 'bin', f'payloadK{in_suffix}.SMAP.lzma'),
        os.path.join('$builddir', 'contents.arc.d', 'bin', f'loader{in_suffix}.bin.lzma'),
        os.path.join('$builddir', 'contents.arc.d', 'bin', f'version{out_suffix}.bin'),
    ]
    for region in ['P', 'E', 'J', 'K']:
        in_paths += [os.path.join(
            '$builddir',
            'contents.arc.d',
            'bin',
            f'payload{region}{in_suffix}.SMAP.lzma',
        )]
    if profile == 'RELEASE':
        in_paths += [
            os.path.join('$builddir', 'contents.arc.d', 'channel', 'boot.dol.lzma'),
        ]
    n.build(
        os.path.join('$builddir', f'contents{out_suffix}.arc'),
        'arc',
        in_paths,
        variables = {
            'arcin': os.path.join('$builddir', 'contents.arc.d'),
            'args': ' '.join([
                '--renamed payloadPD.SMAP.lzma payloadP.SMAP.lzma',
                '--renamed payloadED.SMAP.lzma payloadE.SMAP.lzma',
                '--renamed payloadJD.SMAP.lzma payloadJ.SMAP.lzma',
                '--renamed payloadKD.SMAP.lzma payloadK.SMAP.lzma',
                '--renamed loaderD.bin.lzma loader.bin.lzma',
                '--renamed versionD.bin version.bin',
                '--renamed versionT.bin version.bin',
                '--renamed versionR.bin version.bin',
            ]),
        },
    )

for profile in ['DEBUG', 'TEST', 'RELEASE']:
    suffix = profile[0]
    out_file = os.path.join('$builddir', 'stub', f'contents{suffix}.o')
    n.build(
        out_file,
        'incbin',
        os.path.join('$builddir', f'contents{suffix}.arc'),
        variables = {
            'name': 'embeddedContents',
            'path': '/'.join(['$builddir', f'contents{suffix}.arc']),
        },
        implicit = 'Incbin.S',
    )
    code_out_files[profile]['stub'] += [out_file]

for profile in ['DEBUG', 'TEST', 'RELEASE']:
    suffix = profile[0]
    n.build(
        os.path.join('$builddir', 'bin', f'stub{suffix}.elf'),
        'ld',
        code_out_files[profile]['stub'],
        variables = {
            'ldflags' : ' '.join([
                *common_ldflags,
                '-Wl,--defsym,base=0x80100000',
                '-Wl,--entry=start',
                '-Wl,-T,' + os.path.join('common', 'RMC.ld'),
            ]),
        },
        implicit = os.path.join('common', 'RMC.ld'),
    )
    n.newline()

for profile in ['DEBUG', 'TEST', 'RELEASE']:
    suffix = profile[0]
    n.build(
        os.path.join('$outdir', profile.lower(), 'boot.dol'),
        'elf2dol',
        os.path.join('$builddir', 'bin', f'stub{suffix}.elf'),
        implicit = '$elf2dol',
    )
n.newline()

for profile in ['DEBUG', 'TEST', 'RELEASE']:
    n.build(
        os.path.join('$outdir', profile.lower(), 'meta.xml'),
        'cp',
        os.path.join('meta', profile.lower() + '.xml'),
    )
n.newline()

for profile in ['DEBUG', 'TEST', 'RELEASE']:
    in_suffix = 'D' if profile == 'DEBUG' else ''
    out_suffix = profile[0]
    n.build(
        profile.lower(),
        'phony',
        [
            os.path.join('$builddir', 'bin', f'payloadP{in_suffix}.elf'),
            os.path.join('$builddir', 'bin', f'payloadE{in_suffix}.elf'),
            os.path.join('$builddir', 'bin', f'payloadJ{in_suffix}.elf'),
            os.path.join('$builddir', 'bin', f'payloadK{in_suffix}.elf'),
            os.path.join('$builddir', 'bin', f'loader{in_suffix}.elf'),
            os.path.join('$outdir', profile.lower(), 'boot.dol'),
            os.path.join('$outdir', profile.lower(), 'meta.xml'),
        ]
    )
n.newline()

n.build(
    'all',
    'phony',
    [
        'debug',
    ],
)
n.newline()
n.default('debug')

if args.dry:
    with open('build.ninja', 'w') as out_file:
        out_file.write(out_buf.getvalue())

    raise SystemExit

out_file = tempfile.NamedTemporaryFile("w+", delete=False)
out_file.write(out_buf.getvalue())
out_file.close()
n.close()

try:
    proc = subprocess.run(("ninja", "-f", out_file.name, *ninja_argv))
except KeyboardInterrupt:
    returncode = 130 # 128 + SIGINT
else:
    returncode = proc.returncode

os.remove(out_file.name)
sys.exit(returncode)
