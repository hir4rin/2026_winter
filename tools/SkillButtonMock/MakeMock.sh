#!/bin/sh
# 〜_src.html の画像を埋め込んで 〜.html を作る(全部のページ)
cd "$(dirname "$0")"
B=../../2026_winter/data/UI/button
for name in skill_button_mock skill_button_design_mock skill_button_detail_mock skill_button_color_mock skill_button_motion_mock skill_button_kind_mock skill_button_aura_mock skill_button_fx_mock skill_button_rpg_mock skill_icon_mock; do
  cp ${name}_src.html ${name}.html
  for f in X Y A B LB; do
    d="data:image/png;base64,$(base64 -w0 $B/$f.png)"
    sed -i "s#\.\./\.\./2026_winter/data/UI/button/$f\.png#$d#g" ${name}.html
  done
  d="data:image/jpeg;base64,$(base64 -w0 bg_game.jpg)"
  sed -i "s#url(bg_game\.jpg)#url($d)#g" ${name}.html
  for f in fx_weak_sheet_128 fx_heavy_sheet_128; do
    d="data:image/png;base64,$(base64 -w0 $f.png)"
    sed -i "s#\"$f\.png\"#\"$d\"#g" ${name}.html
  done
done
