# UIF-07-66 Parameter Control Track PropertiesのObjectタブ

## 原版と比較入力

O。図47（391×200 px）を目視した。モデルレスの `Parameter Control Track Properties` で右端の `Object` タブに点線のフォーカス枠がある。枠内には `Object:` と `PChannels:` が縦に並び、横長の溝付きの欄に `Echo1` と `11` が見える。枠の左右はx=21、373、上端はy=76で、欄の上辺はy=112、144。原版でのキーによるタブ移動、欄の編集可否と動作は未観測。図と操作記録は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#展開曲線の入力properties) · [図47](../../legacy/windows/docs/analysis/original-gui/figures/param-47-object-tab.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-66/original.sha256)

D・L。UIF-07-65で保持した幅別のFarmGameProjectを別々に複製した。macOS 15.6.1、Retina 2×、独立した設定のReleaseでFile > Open Projectから開いた。停止中のSfxAlarmを最大化し、`Echo1 / PChannel 11 / WetDryMix` の展開行でトラック側を選んでF11を押した。修正前のObjectではクラスIDの16進表記と再生に関する注意を表示し、PChannelsの値は下端で切れていた。縦スクロールが必要だった。[比較入力の来歴](ui-fidelity-uif-07-65-2026-11-17.md#保存と判定) · [修正前のObject](../../local/evidence/ui-fidelity/UIF-07-66/before-object.jpg)

## 配置と操作

I。埋め込みAudioPathに解決できたエフェクトをトラック側のObjectで表示するときは、既存のPChannel・バッファ・クラス・出現順の解決を使って対象名を取得する。エフェクト名と保存上の番号から得たPChannelを枠内の読み取り専用ラベルに表示する。画面上の対象追加はTimelineの `Add New Parameter...` から行う。[パネルの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L4156) · [対象の解決](../../apps/desktop/src/editors/ProducerProperties.cpp#L6225)

L。1280 ptと900 ptで `Object: Echo1` と `PChannels: 11` をスクロールなしで目視した。391×200 ptのProperties内で、枠の左右x=21、373 pt、上端y=76 ptと、欄の上辺y=112、144 ptが原版画像の座標に一致した。フォント、溝の色と線の太さは近似し、タイトルバーはmacOSのものを使う。[1280 ptのObject](../../local/evidence/ui-fidelity/UIF-07-66/wide-object.jpg) · [900 ptのObject](../../local/evidence/ui-fidelity/UIF-07-66/narrow-object.jpg) · [枠と欄の実測](../../local/evidence/ui-fidelity/UIF-07-66/verification.json)

L。両幅で各欄をクリックして数字キーを押しても値とタブ見出しのフォーカスを保持した。左右矢印でFlagsへ移動して戻ると、同じ2値を表示した。1280 ptは閉じるボタン、900 ptはF11で閉じ、クリックを挟まずにOption＋右でTimelineを1 tick進めた。900 ptでは同じトラックのメニューから `Add New Parameter...` を開き、`Tools` とSegmentのAudioPathを選ぶと `New Velocity Tool / Velocity Gain` を確定できる状態だった。Cancelで閉じた。[キー入力後のObject](../../local/evidence/ui-fidelity/UIF-07-66/narrow-object-readonly.txt) · [タブ切替から復帰](../../local/evidence/ui-fidelity/UIF-07-66/narrow-object-return.txt) · [Timelineへの復帰](../../local/evidence/ui-fidelity/UIF-07-66/narrow-focus.txt) · [追加候補の入口](../../local/evidence/ui-fidelity/UIF-07-66/narrow-velocity-entry.txt)

## 保存値と判定

L・D。幅別Projectの21ファイルは内容と更新時刻が一致した。RIFFでGroup 1、PChannel 11、WetDryMixのSine 1件（409〜1688 ticks、27.16049〜75.30865）、Waveと埋め込みAudioPath、Project参照20件を保持した。修正して受入。Parameter Control資料の18/33図を目視した。ReleaseビルドとCTest 145件に成功。Echoの演奏は別ケースで照合する。次は図48のFlagsタブを照合する。[入力とRIFFの検証](../../local/evidence/ui-fidelity/UIF-07-66/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-66/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-66/ctest-release.log)
