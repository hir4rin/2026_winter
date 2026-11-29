#!/bin/sh
# ult_active_mock_src.html の @@名前@@ をゲームの画像(base64)に置き換えて ult_active_mock.html を作る
cd "$(dirname "$0")"
HUD=../../2026_winter/data/UI/HUD
cp ult_active_mock_src.html ult_active_mock.html
for n in UltGaugeBase UltGauge UltGaugeColor hud_ultglow hud_spark; do
  b=$(base64 -w0 "$HUD/$n.png")
  printf '%s' "data:image/png;base64,$b" > _tmp.txt
  awk -v key="@@$n@@" 'BEGIN{getline v < "_tmp.txt"} {i=index($0,key); while(i>0){$0=substr($0,1,i-1) v substr($0,i+length(key)); i=index($0,key)} print}' ult_active_mock.html > _out.html && mv _out.html ult_active_mock.html
done
rm -f _tmp.txt
