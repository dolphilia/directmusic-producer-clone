# UIF-07-95 Undo後にSineを再選択

## 原版と比較条件

O。図14は `Echo1-WetDryMix Properties` の391×200 pxの切り抜き。`Curve(s)` はTypeにSine、開始 `1:2:1:-34`、終了 `1:3:4:-47`、Duration `0:1:3:-13`、Start Value 79.000、End Value 16.000を表示する。本文もUndo後の保存値として79.000→16.000を記録している。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。本文が参照するWindows側の監査JSONは作業ツリーと指定の調査コミット2件で見つからなかった。原版の保存値は本文の報告を根拠とし、クリック座標と時刻線は図14の範囲外だった。[図14](../../legacy/windows/docs/analysis/original-gui/figures/paramf-14-undo-rounding.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#重なり全選択と一括反転) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-95/original.sha256)

D・L。UIF-07-87で保存した幅別Projectを独立したコピーにし、macOS 15.6.1・Retina 2×のReleaseで1280 ptと900 ptを照合した。SfxAlarmを最大化して横ズームを5回押した。900 ptでは比較用の設定でPropertiesを曲線の下に置いた。図11の上下反転を保存し、WetDryMixの空白からCtrl＋Zを1回押して2曲線を復元した。[比較入力の来歴](ui-fidelity-uif-07-87-2026-11-17.md#切替と保存の照合) · [Undoの比較条件](ui-fidelity-uif-07-94-2026-11-17.md#修正と再照合) · [900 ptのUndo直後](../../local/evidence/ui-fidelity/UIF-07-95/narrow-undo-detail.png)

## 再選択と保存の照合

L。AudiopathのPropertiesを開いたまま、両幅で本体画像の (748,734) 付近のSineだけが見える塗りを選んだ。Sineの塗りが赤くなって黒いハンドルが現れ、Linearは青かった。時刻線はx=748〜749 Retina pxの1080 ticks、Offsetは0.703秒、入力先はTimeline。窓を開き直さずに `Echo1-WetDryMix Properties` の `Curve(s)` が表示され、TypeはSine、開始 `1:2:1:-34`、終了 `1:3:4:-46`、Duration `0:1:3:-12` を確認した。終了とDurationは比較入力の終点2066 ticksに由来する原版との差が各1 tick。Properties窓の枠と配色にも差が残る。[選択通知](../../apps/desktop/src/Main.cpp#L3673) · [1280 ptの再選択](../../local/evidence/ui-fidelity/UIF-07-95/wide-reselected-detail.png) · [900 ptの再選択](../../local/evidence/ui-fidelity/UIF-07-95/narrow-reselected-detail.png) · [時刻線とフォーカス](../../local/evidence/ui-fidelity/UIF-07-95/narrow-reselected.txt) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-95/narrow-reselected-sheet.jpg)

L・D。Undo前と再選択後のMacの表示はともに78.750→16.250。保存前のSGPは反転後の値を保持し、Save Fileで保存した後のSGPは反転前の入力とUIF-07-94のUndo後の保存物にバイト単位で一致した。RIFFのSineも78.750→16.250で、Linearは25.000→59.000。原版図14のSineとの差は開始値で−0.250、終了値で＋0.250。Mac版で反転前の精度を復元する挙動を採用し、端点値の差を記録して現行実装で受入。他20ファイルとProject参照20件を保持した。試験終了時の確認ではProject側の未保存変更を破棄して保存済みSGPを保持した。追試の14/38図を目視。Release CTest 145件成功。[画像と保存値の検証](../../local/evidence/ui-fidelity/UIF-07-95/verification.json) · [検証スクリプト](../../local/evidence/ui-fidelity/UIF-07-95/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-95/ctest-release.log)
