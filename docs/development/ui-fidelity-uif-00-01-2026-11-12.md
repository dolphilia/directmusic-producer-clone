# UIF-00-01 Viewとツールバーの比較基準

2026-11-12（日本時間）。1280 ptと900 ptのMac Releaseで通常2段・Synth追加3段・全9段を採取した。段高と再起動後の表示を次の比較基準に採用する。アプリ内の `View` を開いた親画面は採取したが、撮影ツールが別ウィンドウのポップアップを含めなかったため、メニュー本体の採寸は保留し、UIF-01-01に引き継ぐ。

## 原版の根拠

原版5.3.0.900の調査用コピー、Windows 11、1280×800、96 DPI。親子とも最大化し、全体図は1280×752 px。UI01本文と7枚を次の順で確認した。これは実操作の記録（O）。メニューの選択や段数の根拠にHelpの図を代用していない。参照先のWindowsローカルのログ・入力は今回の作業コピーには含まれない。[UI01の本文](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md)

| 順 | 画像から確認した状態 |
| --- | --- |
| 1 | 全表示のView。Project TreeからDLS Conditionsまでチェックが入り、Propertiesの上に区切りがある。[toolbar-06](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-06-view-full.jpg) |
| 2 | 全9段。Timelineの上端は y=315。PChannel 1・2を畳み、PChannel 10を展開している。[toolbar-05](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) |
| 3 | 通常のView。Project Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目にチェック。Shift+F11とF11は右列にある。[toolbar-20](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-20-view-compact.jpg) |
| 4 | 通常2段。上端は y=105。先頭の小節とPartの展開を保持している。[toolbar-19](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-19-compact-segment.jpg) |
| 5 | Synth追加3段。Transportの下に診断行が入り、上端は y=135。[toolbar-21](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-21-show-synth.jpg) |
| 6 | 別起動でSegment1を開き直すと2段表示とPChannel 10の展開が戻っている。[toolbar-27](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-27-reopened-segment.jpg) |
| 7 | 別起動後のViewにも同じ4項目のチェックがある。[toolbar-28](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-28-reopened-view.jpg) |

## Macの採取条件と結果

macOS 15.6.1（24G90）、Apple Silicon、固定JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd`。`macos-release`でビルドした実行ファイルを比較用に複製して固定した。Mac側はR7の合成Projectのコピー（L）で、4/4、150 pt／小節、停止中、横位置0、PChannel 1・2を閉じ、10を展開してSegment1の子窓を最大化した。原版とMacのウィンドウ枠、楽器名の並び、素材の差は比較条件として扱う。Macの内容領域は幅1280 ptまたは900 pt、高さ800 pt。画面ファイルは外枠込みで2560×1656または1800×1656 px（2×）。[候補のSHA-256](../../local/evidence/ui-fidelity/UIF-00-01/release.sha256) · [ソースと作業ツリー](../../local/evidence/ui-fidelity/UIF-00-01/source-state.txt) · [ソースのSHA-256](../../local/evidence/ui-fidelity/UIF-00-01/source.sha256) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-00-01/input-before.sha256) · [初期設定](../../local/evidence/ui-fidelity/UIF-00-01/initial.settings)

画像の左上を原点とし、原版は96 DPIのpx、Macは撮影pxを2で割ったptで読む。Tree境界は作業領域との境、最初の小節はルーラー左端の線を測った。`File` の文字の左端は原版 x≈31、Mac x≈13.5。メニューバー自体は両方とも x=0から始まる。原版のメニュー下端は y≈45、Macは外枠込みで y≈52。Windowsの撮影強調とタイトルバーの差は段高に含めない。

| 条件 | メニュー下端から作業領域上端まで（2／3／9段） | 同じ下端からルーラーまで | Tree境界／第1小節のx |
| --- | ---: | ---: | ---: |
| 原版 1280 px | 60／90／270 px | 60／90／270 px | 約183／274 px |
| Mac 1280 pt | 60／90／270 pt | 87／117／297 pt | 184／271 pt |
| Mac 900 pt | 60／90／281 pt | 87／117／308 pt | 184／271 pt |

1280 ptの段高は原版の観測値に一致した。MacではPart／Snap／PChannelの操作列がルーラーの上に27 ptあり、同じ段高でもルーラーは下にある。900 ptの全表示ではSecondaryの横スクロールに11 ptを使う。3状態の切替で第1小節の横位置、PChannel 10の展開、停止中の対象と時刻は保たれた。900 ptの原版画像はUI01にないため、同幅の結果はMac側の到達性を示す。[1280 ptの2段](../../local/evidence/ui-fidelity/UIF-00-01/1280-compact.jpg) · [3段](../../local/evidence/ui-fidelity/UIF-00-01/1280-synth.jpg) · [9段](../../local/evidence/ui-fidelity/UIF-00-01/1280-all.jpg) · [900 ptの2段](../../local/evidence/ui-fidelity/UIF-00-01/900-compact.jpg) · [3段](../../local/evidence/ui-fidelity/UIF-00-01/900-synth.jpg) · [9段](../../local/evidence/ui-fidelity/UIF-00-01/900-all.jpg) · [測定座標](../../local/evidence/ui-fidelity/UIF-00-01/measurements.json)

## 操作と引継ぎ

- 1280 ptでアプリ内のViewから矢印とEnterでSynth Statusを表示し、残りの項目を切り替えて全9段にした。900 ptに縮め、アクセシビリティ経由でSecondaryの横スクロール位置を149 ptにすると第4枠の操作部が見えた。第4枠の設定を開いてCancelで閉じ、3段から2段へ戻した。通常のViewを開いてEscで閉じた後もSegment1とPChannel 10の状態は保たれた。[右端の第4枠](../../local/evidence/ui-fidelity/UIF-00-01/900-all-scrolled.jpg) · [第4枠の設定](../../local/evidence/ui-fidelity/UIF-00-01/900-slot4-options.jpg) · [画面状態の記録](../../local/evidence/ui-fidelity/UIF-00-01/accessibility.json)
- 通常終了し、同じReleaseを `--ui-settings` だけで別起動した。ProjectがTreeに復元された。Treeを開いてSegment1をダブルクリックし、子窓を最大化すると2段表示、PChannel 10の展開、先頭位置が戻った。Projectと2つのSegmentは採取前のSHA-256と一致した。ReleaseのCTestは144件成功。[別起動](../../local/evidence/ui-fidelity/UIF-00-01/1280-reopened.jpg) · [再起動に使った設定](../../local/evidence/ui-fidelity/UIF-00-01/capture.settings) · [CTest](../../local/evidence/ui-fidelity/UIF-00-01/ctest-release.log)
- アプリ内のViewを開いたときの見出しの選択表示を保存した。ポップアップはこの採取に写らないため、チェック列・区切り・アクセラレータ列の見た目は未検証。macOSメニューバー側ではアクセシビリティで項目名の並びを読み、Propertiesの後にZoom In／OutとTransportがあることを確認した。アプリ内も同じ項目モデルを使うが、描画の一致は別に検証する。[1280 ptでViewを開いた親画面](../../local/evidence/ui-fidelity/UIF-00-01/1280-view-parent.jpg) · [900 ptの親画面](../../local/evidence/ui-fidelity/UIF-00-01/900-view-parent.jpg) · [現行のメニューモデル](../../apps/desktop/src/Main.cpp#L697)

次は **UIF-01-01**。同じ設定と素材で1280 ptの通常2段を開き、アプリ内の `View` をクリックするところから始める。ポップアップ本体の採取方法を確保し、原版 `toolbar-20-view-compact.jpg` とチェック列・項目間隔・区切り・キー表示を比べる。[計画の最初の作業単位](../plans/macos-original-gui-refinement-plan.md#7-最初の作業単位)
