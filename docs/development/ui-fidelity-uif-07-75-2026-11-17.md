# UIF-07-75 曲線全体の移動をUndoした直後

## 原版と比較条件

O。図56（1280×752 px）と操作表を照合した。曲線全体の移動をCtrl+Zで一度取り消すと、開始と終了の時刻が `1:1:3:17 → 1:3:3:8` に戻った。選択の赤が青になり、時刻線はドラッグ開始位置のx=400にあった。TreeではSfxAlarmの子であるAudiopathが選ばれ、開いていたシートが同じ位置の `Audiopath Audiopath Properties` に切り替わった。Audiopathタブに点線枠、隣にInfoタブ、灰色のName欄に `Audiopath` が見える。操作表にはUndo後の終了値59.000と、移動前の58.750との差が記録されている。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図56](../../legacy/windows/docs/analysis/original-gui/figures/param-56-undo-move.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#形状反転端点と移動) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-75/original.sha256)

D・L。UIF-07-73の端点編集後を幅別に複製し、macOS 15.6.1のRetina 2×で各コピーを開いた。子窓を最大化し、横ズームを5回押してWetDryMixを展開した。入力は409〜1940 ticks、Linear、値は `24.691 → 58.025`。Propertiesを開いたまま、曲線の内側をRetina画像上の (790, 605) から (812, 613) へドラッグし、同じ編集セッションでCommand+Zを一度押した。修正前も青の曲線に戻った。時刻線は移動後の開始時刻524 ticksにあり、シートは `SfxAlarm Segment Properties` だった。[比較入力の来歴](ui-fidelity-uif-07-73-2026-11-17.md#保存別起動と判定) · [修正前のUndo](../../local/evidence/ui-fidelity/UIF-07-75/wide-baseline-undo-detail.png) · [修正前のProperties](../../local/evidence/ui-fidelity/UIF-07-75/wide-baseline-undo-properties.jpg)

## 修正と再選択前の結果

I。Echo曲線全体の移動を履歴上で区別し、つかんだ時刻に時刻線を置いた。Undoで選択を解除して文書履歴を復元し、同じSegmentの埋め込みAudioPathのTree選択とPropertiesへ切り替える。シートは曲線Propertiesの位置と大きさを引き継ぐ。Audiopathタブの読み取り専用Nameは埋め込みRIFFの名前を使う。Infoタブの内容は図56では未観測であり、Macでは同じRIFFのGUIDを読み取り専用で表示した。[移動の履歴](../../apps/desktop/src/editors/Timeline.cpp#L7651) · [Undoと選択の更新](../../apps/desktop/src/Main.cpp#L2220) · [AudioPathのペイン](../../apps/desktop/src/editors/ProducerProperties.cpp#L1059)

L。1280 ptと900 ptでUndo直後を採取した。赤い曲線が青へ戻り、黒い選択ハンドルが消えた。青い塗りの横端はRetina画像のx=620〜911に戻り、時刻線はドラッグ開始位置のx=790〜791、1300 ticksにあった。TreeのAudioPathが選ばれ、子窓とPrimary Segmentの表示はSfxAlarmだった。Command+Z直後のアクセシビリティ出力はEditを示した。シートを前面に出すとAudiopathタブにフォーカス枠があり、左右キーでInfoとAudiopathを往復した。両幅で変更前後のシートは391×172 ptの内容領域と同じ位置を保った。Macではタイトルバーがネイティブで、青い曲線に原版の細い外枠がない。[1280 ptのUndo](../../local/evidence/ui-fidelity/UIF-07-75/wide-final-undo-detail.png) · [900 ptのUndo](../../local/evidence/ui-fidelity/UIF-07-75/narrow-final-undo-detail.png) · [Treeの選択](../../local/evidence/ui-fidelity/UIF-07-75/wide-final-undo-tree-detail.png) · [Audiopathタブ](../../local/evidence/ui-fidelity/UIF-07-75/narrow-final-undo-properties.jpg) · [Infoタブ](../../local/evidence/ui-fidelity/UIF-07-75/narrow-final-info.txt)

## 復元と判定

L・D。移動後にSfxAlarm.sgpの未保存印が付き、Undo一回で消えた。Macの履歴は移動前の文書バイト列を復元し、保存済みの内容との全バイト比較で未保存印を決める。このケースでは移動前の409〜1940 ticksと `24.691 → 58.025` に相当する保存状態へ戻った。原版で観測された終了値0.250の差は残差として記録する。再選択と保存を行わずに終了し、幅別コピー42ファイルと複製元42ファイルのハッシュ・更新時刻、Project参照20件を照合した。[Undo直後の状態](../../local/evidence/ui-fidelity/UIF-07-75/wide-final-undo.txt) · [文書履歴と未保存判定](../../modules/project/src/document.cpp#L152) · [RIFF・画像・ファイルの検証](../../local/evidence/ui-fidelity/UIF-07-75/verification.json)

修正して受入。Parameter Control資料の27/33図を目視した。Release CTest 145件成功。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-75/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-75/ctest-release.log)
