# UIF-05-09 PChannel 10のInstrumentを有効にしてRoomを選ぶ

## 原版の観測

O。DirectMusic Producer 5.3.0.900の3枚を目視した。PChannel 10のPropertiesではInstrumentのチェックが外れ、Standardボタンは灰色で、右は `GM (0, 0, 0)`。チェックを入れるとStandard、Room、Power、Electronic、TR-808、Jazz、Brush、Orchestra、SFX、区切り、Other DLS...の順で選べる。Roomの確定後は `GM (0, 0, 8)`、Transposeはチェック付きでOct 0・Int None。Vol 64とPan R1はチェックが外れたまま。原版の保存データは今回の資料に含まれていない。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#pchannel-210ドラムキットと-dls) · [初期状態](../../legacy/windows/docs/analysis/original-gui/figures/timed-80-drum-properties.jpg) · [ドラム一覧](../../legacy/windows/docs/analysis/original-gui/figures/timed-82-drum-kits.jpg) · [Room適用後](../../legacy/windows/docs/analysis/original-gui/figures/timed-83-drum-room.jpg)

## macOS Release版の修正と照合

L。UIF-05-08でPChannel 1・2・10を保存したBand StudyとSegment1を3組に複製した。macOS 15.6.1、Retina 2×、Band0を最大化。修正前もPChannel 10の灰色のStandard、Instrument有効化、Roomと `GM (0, 0, 8)` が成立した。Room選択後のTransposeチェックは外れていた。[修正前のRoom](../../local/evidence/ui-fidelity/UIF-05-09/baseline-room.jpg)

I。原版画像の遷移に合わせ、Bank適用前のStandardで移調が無効かつ0の打楽器割当にキットを選んだとき、同じ編集で移調0を有効にした。既存の有効な移調や保存されている非ゼロの移調を保持する。ドラムメニューの最小幅は原版画像に沿って160 ptにした。保存形式上の移調フィールドと有効フラグの意味はSDKに従う。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [DMUS_IO_INSTRUMENT](https://learn.microsoft.com/en-us/previous-versions/ms807928%28v%3Dmsdn.10%29)

L。1280／900 ptでStandard行のダブルクリック、Instrumentの有効化、ボタンから下矢印2回とReturnによるRoomの選択を照合した。1280 ptではメニューをEscで閉じると有効なStandardのまま。Roomの確定後はInstrumentとTransposeがオン、Oct 0・Int None、PanとVolはオフのままだった。Band一覧ではOrgan 1、未割当のPiano 1、Roomを確認した。1280 ptでUndoを2回実行すると有効なStandard、未割当のStandardの順に戻り、RedoでRoomに復帰した。メニューの9キットとOther DLS...の順序、区切り、パッチ対応はReleaseのメニュー生成コードから照合した。Computer Useの採取画像には浮動メニューが含まれず、Macの描画寸法は未計測。[初期状態](../../local/evidence/ui-fidelity/UIF-05-09/main-initial.jpg) · [RoomのProperties](../../local/evidence/ui-fidelity/UIF-05-09/main-room.jpg) · [Band一覧](../../local/evidence/ui-fidelity/UIF-05-09/main-band.jpg) · [項目順](../../local/evidence/ui-fidelity/UIF-05-09/menu.log)

両幅で保存したSGPは全バイト一致。独立したRIFF照合ではPChannel 10の `bins` のみ2バイトが変わり、打楽器パッチ `0x80000000` → `0x80000008`、フラグ `0x1100` → `0x1183` になった。移調0とPan／Vol 64を保持し、PChannel 1・2のレコード、論理2304・実2303 ticks、3組のPROも一致した。両幅の別プロセスでRoom、`GM (0, 0, 8)`、移調0のチェックを再確認し、900 ptでOrgan 1のPan R29・Vol 92も照合した。Release CTestは145件成功。[900 ptの再読込](../../local/evidence/ui-fidelity/UIF-05-09/narrow-reopened.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-09/ax.json) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-09/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-09/ctest-release.log)

Instrument有効化、Room選択、移調0とパン・音量の状態、保存と復元を受入。MacのPropertiesにはネイティブタイトルバーとDetailsタブがあり、Priorityの未適用時は原版に見える15を表示していない。試聴と再生は今回の照合に含めていない。
