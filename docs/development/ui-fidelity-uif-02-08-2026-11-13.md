# UIF-02-08 LoopのClock Time Loopingチェック欄

## 原版の根拠と受入条件

- O。Repeat 0の初期画面ではRepeatにフォーカスが入り、時刻欄とResetは無効。TabはInfinite、Clock Time Looping、Loopの見出しへ進む。Repeat 1ではClock Time Loopingのオン・オフで有効な時刻欄が切り替わる。Music TimeではStartとEnd各4欄、Clock Timeではミリ秒のStartとEndを通り、Reset、Loop見出しに進む。[原版のLoop](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md#loop-ページ) · [Tabの実測](../../legacy/windows/docs/analysis/original-gui/seg-10-info-keyboard.md)
- O。391×200 pxの原版ではチェック枠が約12 px角で、中心は左から約186 px。Clock TimeをオンにしてResetを押すと、Music Timeの端点が全長に戻り、ミリ秒の値は保持された。Music TimeのReset後の保存値は先頭と長さに一致した。[チェック枠](../../legacy/windows/docs/analysis/original-gui/figures/props-11-clock-loop-on.jpg) · [Reset前後の操作と保存](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#clock-time-looping)
- L。修正前は丸みのあるチェック欄と座標順のTab。Clock TimeオンでResetを押すとミリ秒の端点が初期化された。20小節の比較にはUIF-02-05と同じ合成Projectを使用する。[以前のReset](reconstruction-gui-clock-loop-2026-11-12.md) · [比較素材](ui-fidelity-uif-02-05-2026-11-13.md)

1. 391×200 ptの浮動窓で角形のチェックと点線フォーカス、チェックされた状態、両方式の無効欄とResetを確認する。
2. Repeat 0、Repeat 1のMusic TimeとClock Time、InfiniteでTab順と有効欄を照合する。マウスとSpaceで切り替え、逆Tabでも確認する。
3. 両方式の端点を設定して保存する。ResetでMusic Timeの端点を全長に戻し、Clock Timeの端点を保持することを保存値と別起動で照合する。Undoと別文書の保持を確認する。

## 実装とReleaseでの結果

原版5.3.0.900の391×200 pxと、macOS 15.6.1の391×200 pt（Retina 2倍、撮影782×400 px）を比較した。4/4、20小節、120 BPMの同じMac用Projectで変更前の410×410 ptと変更後を採取。チェック欄は12 pt角で中心が左から186 pt、上から94 pt。RepeatとClock Timeを上段に置き、Music Timeの2行とResetを小窓内に収めた。Infiniteも角形のチェック描画を共用する。チェックのAX名とトグル状態はJUCEの既存経路を使う。[変更前](../../local/evidence/ui-fidelity/UIF-02-08/before-zero.jpg) · [原版とMacの比較](../../local/evidence/ui-fidelity/UIF-02-08/clock-loop-comparison.png) · [実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

| 条件 | Releaseでの観測（L） |
| --- | --- |
| Repeat 0、Clock Timeオフ | Repeatの0が選択された。TabでInfinite、Clock Time Looping、Loop見出し、Repeatへ。チェック欄の点線を確認し、無効な時刻10欄とResetを飛ばした。初期のMusic Time Endは1:1:1:0。Repeatを1にすると21:1:1:0になった。[初期画面](../../local/evidence/ui-fidelity/UIF-02-08/zero-repeat.jpg) · [チェックのフォーカス](../../local/evidence/ui-fidelity/UIF-02-08/zero-tab-2.jpg) |
| Repeat 1、Music Time | Repeat、Infinite、Clock Time Loopingから、Loop StartのBar・Beat・Grid・Tick、Loop EndのBar・Beat・Grid・Tick、Reset、Loop見出しへ。逆TabでResetとEndのTick・Gridを確認した。[8欄の順番](../../local/evidence/ui-fidelity/UIF-02-08/music-tab-contact.png) · [逆Tab](../../local/evidence/ui-fidelity/UIF-02-08/music-back-2.jpg) |
| Repeat 1、Clock Time | Spaceでチェックが付き、Startにフォーカス。Music Timeの8欄は数値を保って無効化された。RepeatからのTabはInfinite、チェック、Start、End、Reset、Loop見出しへ進む。マウスでチェックを外すとチェック欄にフォーカスが残り、時刻欄の有効状態が入れ替わった。[Space](../../local/evidence/ui-fidelity/UIF-02-08/clock-on-space.jpg) · [Tabの順番](../../local/evidence/ui-fidelity/UIF-02-08/clock-tab-contact.png) · [クリックでオフ](../../local/evidence/ui-fidelity/UIF-02-08/reopened-clock-off.jpg) |
| Infinite、Music Time | クリックでInfiniteにフォーカスが入り、Repeatは1を表示したまま無効。チェック、Music Timeの8欄、Reset、Loop見出しの順に進む。Infiniteを解除するとRepeat 1に戻った。[Infinite](../../local/evidence/ui-fidelity/UIF-02-08/infinite-click.jpg) · [有限に復帰](../../local/evidence/ui-fidelity/UIF-02-08/finite-restored.jpg) |

### 保存、別起動と再演奏

`segh` を独立に読み、下記の値を照合した。GUIDとトラックを含む他のRIFFチャンク、ProjectとSegment2は前後で一致。ResetのUndoでClock Timeの編集直後と全バイト一致し、Reset後のSGPの別プロセス起動では1:1:1:0〜21:1:1:0と1000〜5000 msが復元された。[原版のReset前後](../../local/evidence/ui-fidelity/UIF-02-08/original-clock-reset.png) · [MacのReset後](../../local/evidence/ui-fidelity/UIF-02-08/clock-reset-saved.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-02-08/reset-reopened.jpg) · [保存値と操作の検査](../../local/evidence/ui-fidelity/UIF-02-08/verification.json)

| 変更 | Repeat | Clockフラグ | Music Time端点（ticks） | Clock Time端点（100 ns） |
| --- | ---: | ---: | --- | --- |
| Music Timeで2〜4小節目の先頭 | 1 | 0 | 3072／9216 | 0／0 |
| Clock Timeで1000〜5000 ms | 1 | 2 | 3072／9216 | 10000000／50000000 |
| Clock TimeオンのままReset | 1 | 2 | 0／61440 | 10000000／50000000 |

全長を保存するようにしたため、Lengthの変更で全長のMusic Timeループも伸縮させた。個別に設定した端点を除外する短縮は従来どおり拒否する。この扱いはMac側の判断で、短縮と延長、Clock Time端点の保持を既存の長さ編集テストに追加した。[長さ変更](../../modules/formats/src/segment_edit.cpp) · [回帰試験](../../tests/segment_edit_tests.cpp)

別プロセスでReset後のClock Time設定を復元し、先頭から再演奏した。48 kHzのCore Audio callbackで1回、192,000フレーム（4秒）の折り返しを観測。Elapsed 9.000秒、Offset 5.000秒で自然終了し、非無音80,061フレームを記録した。Releaseのビルド、`segment_clock_loop`を含むCTest 144件、ZIP内の実行ファイル一致を確認した。[再演奏の観測](../../local/evidence/ui-fidelity/UIF-02-08/replay-series.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-02-08/ctest-release.log) · [配布候補のSHA-256](../../local/evidence/ui-fidelity/UIF-02-08/release-archive.sha256)

### 近似と未観測

- Repeat 0でClock Timeをオンにした原版の記録は確認できなかった。Macで従来どおりミリ秒欄とResetに到達できることを確認した。Spaceでオンにした後は、原版のクリック時と同じStartにフォーカスを移す。[Repeat 0のClock Timeオン](../../local/evidence/ui-fidelity/UIF-02-08/zero-clock-on.jpg)
- 数値欄・スピン・Resetの輪郭と文字はMacの描画を使う。押下中の一瞬とチェック自体が無効な状態は画像未採取。原版の入力境界、逆順の時刻を許容する挙動、ミリ秒の桁あふれは別ケース。今回の音声はCore Audio callbackで観測し、音響録音・聴取は未実施。

## SEG-10の画像確認

本文と18枚を掲載順に目視した。Loopの無効欄、チェックの形、Reset前後は個別に確認した。原版の保存値と操作順は本文に記録された観測値を使った。[一覧1〜9](../../local/evidence/ui-fidelity/UIF-02-08/original-contact-1.jpg) · [10〜18](../../local/evidence/ui-fidelity/UIF-02-08/original-contact-10.jpg) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-02-08/original.sha256)

| 原版画像（O） | 読み取った状態 | 照合先 |
| --- | --- | --- |
| `props-01-tree-context.jpg` | Treeの論理行とPropertiesの入口 | UIF-02-01 |
| `props-02-main.jpg` | 20 Barsと初期Start | UIF-02-09、UIF-03 |
| `props-04-start-tab.jpg` | Barを上げ、TabでBeatへ | UIF-03 |
| `props-06-length-unapplied.jpg` | 21小節を入力した確定前のLength | UIF-02-09 |
| `props-07-length-cancel.jpg` | 取消し後に20 Bars、Start Bar 2 | UIF-02-09 |
| `props-08-loop.jpg` | Repeat 0、端点とResetは無効 | UIF-02-08 |
| `props-09-loop-repeat-one.jpg` | Repeat 1、Music TimeとResetが有効 | UIF-02-08 |
| `props-10-loop-infinite.jpg` | InfiniteでRepeatの1を保持して無効 | UIF-02-08 |
| `props-11-clock-loop-on.jpg` | Clock Timeの2欄が有効、Music Timeを保持して無効 | UIF-02-08 |
| `props-12-info.jpg` | Infoの各欄とEdit GUID | UIF-02-05、UIF-03 |
| `props-13-guid-dialog.jpg` | 初期GUIDと無効なOK | UIF-03 |
| `props-14-guid-generated.jpg` | GUID生成後にOKが有効 | UIF-03 |
| `props-18-boundary.jpg` | Immediateと無効なAlign Options | UIF-02-06、UIF-04 |
| `props-19-boundary-options.jpg` | Performance Boundaryの9候補 | UIF-04 |
| `props-20-boundary-align.jpg` | Align選択で時刻の4択が有効 | UIF-04 |
| `props-22-panel-resize-attempt.jpg` | 右下のドラッグで寸法を維持して移動 | UIF-02-05〜08 |
| `props-23-tree-target-segment2.jpg` | Tree・Properties・TransportはSegment2、エディターはSegment1 | UIF-02-01、UIF-04 |
| `props-26-f11-show.jpg` | F11でTimelineのTimeSig Track Propertiesを表示 | UIF-03 |
