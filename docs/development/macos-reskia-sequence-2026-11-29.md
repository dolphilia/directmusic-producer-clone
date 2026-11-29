# 横表示SequenceのReskia比較試作

2026-11-29。第1段階は実装済み、受入継続中。現行JUCEウィンドウで横表示Segmentを開き、「表示」→「シーケンス描画」で現在のTimelineの描画方式を変更する。起動時はJUCE。Sequenceの背景、鍵盤、グリッド、ノート、CCと挿入位置矩形を、既存の座標計算と描画順でReskiaのCPUラスタへ描く。共通ルーラーと全トラックをまたぐ位置線は既存経路を使う。入力、試聴、編集と履歴は同じTimelineに残る。[移行計画](../plans/macos-reskia-rendering-migration-plan.md)

## 候補と入力

証拠の採取先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/`。基準ソースは `d9ecc76d` と作業中の鍵盤カーソル修正（`baseline.patch`）。JUCE 9.0.5は `d60b7a78030661574a615b586d9325ba7a7fa7dd`。C版で検証済みのReskia `b7e15639ead362c657bc63224b20539c536ae0b5` のCPU専用ビルドと同じヘッダーを使用した。実行ファイルとライブラリのSHA-256を記す。

| 対象 | SHA-256 |
| --- | --- |
| JUCE Baseline | `ff686ae2fd1368589fee1c72aa0caeb0074f8299da846ba80f9a09cdaac6fcc4` |
| Sequence Comparison（通常GUI操作） | `90b2dddf7cda08e372f1af47fd8f988fb2f9b52b2776a9366e5aa5e626a163e2` |
| Sequence Diagnostics（画像・初回計測・別起動） | `0b606f2150e40f6249b70bc833818354c8e979d4dc8126cf4d9e3d442895d7a3` |
| Sequence Counters（方式別の音声コールバック計測） | `7942c0b9fa224132d9ba319c79190bfb7eb66270bec8aeefa20e6fd8ab8ec908` |
| Sequence Path Builder（輪郭生成修正後の候補） | `7139f33c42a980a6884ed5ebd9275c29455bfb46d38e94d4a675adb3a7cead40` |
| libreskia.dylib | `5e9075b1ab3a0c1e3146657a2452bbba851fab225726787a265373db671dd10e` |
| EditPosition.sgp | `88c17a7f44a926b098a110596d09c73c1ad4068763ae8c34f8d71eef35868cbe` |
| Capture Notes.sgp（WGUI-11-03の元入力） | `75645beb8e61b09386b65f01765cfbf6077bcdb2d5ab1d4b3df4480f0e4fd3e5` |
| Stage.sgp（再生計測） | `e917893742420ced11d5a863f771d0845c03cf610c70082ee32bd74c4b118f19` |
| Transport Study.pro（再生計測Project） | `16c6c25f2ac633f386fbe80f31393e574022c4fc828ea506f28677a34bea5c55` |

通常構成は `cmake --preset macos-release`。試作構成は同じプリセットに `-DPRODUCER_DESKTOP_RESKIA=ON`、固定したヘッダーのルートを指定する `-DPRODUCER_DESKTOP_RESKIA_ROOT=…` とCPUバイナリを指定する `-DPRODUCER_DESKTOP_RESKIA_LIBRARY=…/libreskia.dylib` を追加する。いずれも外部ディスクのビルド先を指定する。試作では `Contents/Frameworks/libreskia.dylib` を使う。[外部ディスクの手順](external-storage.md) · [C版CPUビルドの記録](c-prototype-clean-release-2026-11-28.md#gles無効のcpu専用release)

構成とリンクはarm64 Releaseで両構成とも成功。CTestは通常構成と試作構成で各159/159。CMakeでライブラリの読み込みを共有したため、C版CPU構成の増分ビルドと該当するCTest 2/2も確認した。対応するログは証拠先の `configure*.log`、`build*.log`、`ctest*.log` と `linkage.txt`。

試作バンドルに固定コミットのBSD 3-Clauseライセンスを `Contents/Resources/Reskia/LICENSE` として追加した。SHA-256は `7d9dcf7d78528e2b07dc5fa7d9e45ccb4cbb2a02d3bd4a1682b4fad352c1f71f`。追加後も実行ファイルはSequence Path Builderと全バイト一致し、試作構成のCTestは159/159。[第三者ソフトウェア](../../THIRD_PARTY_NOTICES.md#reskia)

## 実機GUIと画像

- 1280 pt・Retina 2倍で `EditPosition.sgp` を開き、JUCE→Reskia→JUCEと往復した。実際のCPUラスタへの切替はメニューと `reskia-1280/app.log` で確認した。時刻2:4:384（3.750秒）で白鍵と黒鍵を押すと、半透明の矩形の音高が変わり、横位置と時刻表示を保持した。診断値は試聴2回、編集位置5,760 tick、非ゼロ出力86,081フレーム。切替後も同じ位置線が隣接トラックへ続いた。 `reskia-1280/monitor.json` を参照。
- 900 pt・Retina 2倍で `PRODUCER_RESKIA_TEST_SURFACE_FAILURE=1` を設定し、Reskiaを選ぶとJUCEへ戻ることをメニューで確認した。 `failure-900/app.log` に描画面作成失敗とJUCE復帰を記録した。
- 同一ビルド、同じ `EditPosition.sgp` と設定で、900／1280 ptの各モードを `--snapshot` で1 ptあたり1 pxのPNGに保存した。Reskia側は `--snapshot-reskia` を追加し、描画ログも確認した。両サイズとも青いノート306 pxの座標と白鍵87行が一致した。色差は900 ptで7,076 px、1280 ptで11,372 px。最大チャンネル差が12より大きい画素は各282 pxで、主に音高とCCの文字付近にあった。背景グラデーションにも小差があった。PNGと比較結果は `screenshots/` に保持した。Retina実機での観察と、この1倍画像の画素照合は別の証拠として扱う。

## 編集、保存と別起動

900 pt・Gridの `Capture Notes.sgp` で、Reskiaを選んだ状態でノートをドラッグした。RIFFの `evtl` を独立に読み、開始4,032→4,416 tick、音高65→66、長さ959、Velocity 100を確認した。1回のUndoで比較用コピーと全バイト一致する状態へ戻った。 `cc-comparison.json` と `reskia-900/moved-note.sgp` に記録した。

同じ編集済み開始状態を持つ別々のコピーを両方式で開き、最初のExpressionを選んで右端をドラッグして保存した。開始4,032 tick、値98を保持し、長さが2,157→2,541 tick、終値が45→54へ変化した。両ファイルのSHA-256は `ce731c0ce7c0177e320316fb6febe12660dbc83917fd36b66e29fb278afcb4f4`。RIFF照合で対象以外の曲線、音符の物理／論理時刻、長さ、音高、Velocity、PChannelも一致した。 `cc-right-edge.json` と `cc-right-edge.sha256` を保存した。

保存済みコピーを新規プロセスで開き、CCレーンの展開後に復元されたExpressionのプロパティを確認した。開始表示は小節2・拍2・グリッド2・tick 0、終了は小節3・拍1・グリッド3・tick 45、値は98→54。起動時のJUCEチェックを確認し、Reskia→JUCEで往復して通常の保存操作を行った。元の保存済みコピーと全バイト一致した。対応するファイル、設定、ログは `reopen/`。

同じ保存済み状態から二つのコピーを作り、900 pt・Snap Noneで同じ音符を同じ座標から移動した。両方式で物理／論理時刻4,032→4,336 tick、長さ959 tick、音高65、Velocity 100、PChannel 1（ファイル上は0）が一致し、保存ファイルは全バイト一致した。選択したノート、編集カーソル2:2:656、ノート表示2.625秒、横スクロール0、Snap NoneとCanvasのフォーカスはReskiaへの切替前後で一致した。Reskiaでの編集後にJUCEへ切り替えてUndo、Reskiaへ戻してRedoした。保存結果はそれぞれ編集前、編集後のファイルと全バイト一致した。実ファイルと解析結果は `none-reskia/`、`none-note.json`、`none-note.sha256` に保持した。

最新候補では描画面の作成失敗を発生させ、JUCEが実際に選択済みであることをメニューとログで照合した。そのまま別コピーで同じSnap Noneのドラッグと通常保存を行い、両方式の成功時と同じSHA-256 `36766e9484bcf416a42e260c9e7d8261206f71da71c7cddbc612fd31c938c2db` を確認した。ログと保存ファイルは `failure-edit/`。

さらに通常候補を別プロセスで起動し、同一入力から作った2つの作業コピーで、GridとNoneそれぞれの音符をダブルクリックで挿入した。Expressionは `Option+Return` で描画を準備し、ドラッグで挿入した。両方式とも音符が2→4件、曲線が3→5件となり、保存したSGPのSHA-256が `be602a8e33c58fd70a12b9d8221a8e984fabeebc3cd65983109c8cd115ab6fe2` で一致した。挿入ノートの開始はGridで物理／論理とも7,296 tick、Noneで物理8,144／論理8,064 tick。Expressionの開始・長さはGridで9,024／1,504 tick、Noneで11,984／1,216 tick。 `insertion/saved.sha256` と `insertion/sequence-fields.json` を参照。

同じ文書を表示したまま900 pt・Retinaで両方式の折りたたみ表示を比較し、ヘッダー、音符の位置、隣接する音色セットの行、表示位置を照合した。ウィンドウ幅を900→1280→900 ptと変更し、Reskiaで折りたたみから展開へ戻した。幅変更の前後で現在位置11,984 tick、時間ズーム0.375、左スクロール位置0を保持した。 `insertion/reskia/width-1280.json` と `width-900-restored.json` を参照。

## ドラッグ中の診断比較

通常候補の外部コピーに、WGUI-11-03で使ったCanvasへの擬似入力を追加した。診断版のSHA-256は `8d9bbe8d1be0615071cfbe8cbff4df84551ba9cae555a3d5fcbbb222bd477997`。900 ptで元の `Capture Notes.sgp` を4つの別プロセスで開き、実機GUIでPitch BendとExpressionを展開した後、同じCanvas入力をGrid／NoneとJUCE／Reskiaの組合せに送った。押下中の操作はCanvasの診断であり、macOSの物理ドラッグ配送を通した先の通常操作とは区別する。[元の診断手順](wgui-11-03-2026-11-20.md#原版の資料と比較条件)

各Snapで18ケースが一致した。ノート移動と左右端、CC移動と右端、レーン境界、取消しの状態を確認した。確定前の文書とUndo深さ、選択、フォーカス、案内カーソルとプレビュー値が一致し、各試行のRIFFも全バイト一致した。変更が発生した各9ケースで1回のUndoとRedoが同じ状態を復元した。ノートのドラッグ中に描画を切り替えた場合はEscを処理した時点、CCの場合はマウスアップで切替が反映された。 `gesture-probe/compare-probe.json` と各試行のPNG、SGP、 `events.json` を参照。

同じCanvasを1倍→2倍→1倍で画像に描き、2倍が1,800×1,190 pxであることと、復帰した1倍画像が初回と全バイト一致することを全4条件で確認した。折りたたみ時の2倍画像も同じ条件で採取した。ここでの倍率は描画先画像の倍率。macOSの画面設定変更を伴う描画は別に確認する。

## 再生中の描画と音声コールバック

900 ptで `Transport Study.pro` の `Stage` を同じプロセス・同じCore Audio出力で各方式1回再生し、再生中にズームと水平スクロールを各方式で繰り返した。画面計測は `PRODUCER_SEQUENCE_PROFILE=1` のCanvas描画時間を再生中に集計した。位置線の別パスは時間に含まれない。 `profile/app.log` と `profile/first-profile-summary.json` を参照。

| 方式 | 描画回数 | 描画p95 | 画像合成p95 |
| --- | ---: | ---: | ---: |
| JUCE | 712 | 1.0037 ms | 0 ms |
| Reskia CPU | 713 | 10.2332 ms | 0.5660 ms |

MacBook Proのスピーカー、48 kHz、512フレーム。2回の再生は18,432 tick（24秒）で自然終了した。2回の累積で非ゼロ出力2,345,013フレーム、Waveストリーム欠落0、モニター欠落0、コールバック時間の最大使用率9.34%。初回のモニターログに続き、期限超過と外部コールバック欠落の件数を診断に追加した。実音の録音・聴取は今回の診断範囲外。

同じ出力で、各方式の計測中にズーム拡大、右スクロール、縮小、左スクロールを3回反復した。12操作とも再生中であり、右スクロールによる表示位置の変化を確認した。各方式でレンダー期限超過、外部コールバック欠落、Waveストリーム欠落、モニター欠落が0件。非ゼロ出力は各1,205,014フレーム、DLS 1,008,000、Wave 504,000フレームで一致した。両方式とも18,432 tick（24秒）で自然終了した。 `profile-counters/report.json` に方式別の再生前後の差分を記録した。

| 方式 | 描画回数 | 描画p95 | 画像合成p95 |
| --- | ---: | ---: | ---: |
| JUCE | 714 | 0.9296 ms | 0 ms |
| Reskia CPU | 710 | 9.8691 ms | 0.5259 ms |

別の再生でプロセスをサンプリングすると、鍵盤の音色名の描画でReskiaのパス編集APIが各セグメントごとにパスを再構築していた。 `profile-counters/reskia-sample.txt` を参照。

輪郭の生成を `SkPathBuilder` で一括するよう変更した。900／1280 ptの同じReskia画像は変更前後でPNGが全バイト一致し、試作構成のCTestは159/159。最新の通常構成も159/159。ソース差分と候補ハッシュは `path-builder/source.patch`、`path-builder/source.sha256`、`path-builder/candidate.sha256` に保持した。

新しい候補の同じ900 pt・Stage・操作12回では、JUCEの描画p95が0.9279 ms、Reskiaが5.3520 ms、Reskiaの画像合成が0.5152 msだった。両方式で24秒での自然終了、レンダー期限超過0、外部コールバック欠落0、Wave欠落0、モニター欠落0。DLSとWaveの出力フレーム数は一致した。自然終了を検出した時点の非ゼロ出力には512フレームの差があった。音声信号のサンプル単位の比較には別の採取が必要。 `path-builder/report.json` に保存した。

## 実機の倍率往復と追加の保存比較

EV2785を物理3,840×2,160のまま、論理解像度1,920×1,080→3,840×2,160→1,920×1,080へ切り替えた。900×623 ptの同じ窓でキャプチャの寸法は1,800×1,246→900×623→1,800×1,246 px。1倍時もJUCEとReskiaを往復し、境界、音符とCCの位置、選択色を照合した。

初回は2倍に戻した直後に旧フレームが一時的に拡大された。描画計測に実デバイス倍率を加え、新規描画がアプリ操作まで発生しないことを確認した。試作窓ではAppKitの `NSWindowDidChangeBackingPropertiesNotification` を受けて再描画するよう修正した。修正後はアプリ側を操作せずにReskiaの描画ログが2.000→1.000→2.000を記録し、文字と罫線が2倍の描画に戻った。文書のSHA-256、現在位置、ズームとスクロールは一致。AppKitが等倍時に窓のx座標を45から130 ptへ調整し、復帰後は45 ptに戻った。候補実行ファイルは `c6a939259eddc93203e0b57bb89703f6461cfd84604b9983bf48529a1b0d344d`。 `backing-repaint/` に候補・入力ハッシュ、ソース差分、画面設定と描画ログを保持した。修正後の通常構成・試作構成でarm64 Releaseの構築と各159件のCTestが成功した。

通常GUIの900 ptで時間ズームを0.375→0.46875、左端を0→563 tickに変更してから、同じ座標で編集を行った。Gridでノートの開始位置4,032→4,800 tick、音高65→66。最初のExpressionの長さ2,541→3,207 tick、終値54→69。続いてNoneで同ノートの長さ959→1,471 tick、別のExpressionの長さ1,504→2,144 tick、終値43→30。2方式のSGPはGridの段階もNoneまで進んだ段階も全バイト一致した。 `scrolled-edit/comparison.json` と `saved.sha256` を参照。

計画の音符移動基準 `EditPosition.sgp` も1280 pt・Gridで別コピーを用いて確認した。物理・論理時刻が3,648→4,416 tick、音高62→63、長さ959、Velocity 100、PChannel 1（ファイル値0）で一致した。保存SHA-256は `71449c1c35e789e76b0df5f9369b65f5a883c0e181394b1fe56504e033de4581`。 `edit-position-save/` を参照。

第1段階の比較基準を確定した。ドラッグ中のEscとレンダラー切替の保留は、稼働中のCanvasに押下・移動・取消しを配送した診断で確認した。macOS入力のみでの追加確認では、自動操作のEscがマウスアップの後に配送されたため、ドラッグ中に届いた場合の結果は取得できていない。次の段階では、この段階で照合した配色・寸法・入力時の表示を共通部品へ引き継ぐ。

## macOSの入力経路でドラッグ中の取消しと切替を確認

Variation Choicesを含む展開候補の実行ファイルは `74dd724da12b642fdd166260a1033425d6c183c99f5698fc5e6bed94f196b079`。同じ署名とハッシュを確認したローカルコピーを900×623 pt、Retina 2倍、日本語、Gridで起動した。macOSのQuartz入力で押下、途中のドラッグ、Esc、解放を個別に送り、押下中の描画切替にはmacOSの［表示］メニュー項目のアクセシビリティ操作を使った。証拠はチェックアウトの `local/reskia-variation-reopen.8ENH3j/` の `native-notes-juce.vYGtUZ/`、`native-cc-reskia.xfmFXJ/` と `notes-and-cc-pixels.json`。

- `EditPosition.sgp` の長いノートをスクリーン座標 `(445,282)` から `(480,270)` まで押したまま移動した。PNGの比較では、選択した音符の左端が770→800デバイス画素へ移り、解放前のEscで770へ戻った。JUCE描画中のReskia要求後もメニューはJUCEにチェックを表示し、Escを送るとReskiaに切り替わった。解放後も位置とUndoの無効状態を維持した。Reskia描画からの取消しも同じ画像上の位置へ戻り、JUCEへ切り替わった。8個の入力ファイルのハッシュは試験の前後で一致した。
- `Capture Notes.sgp` のCCを展開し、Expressionの最初の曲線の右端をスクリーン座標 `(520,536)` から `(550,527)` までドラッグした。JUCE中に要求したReskiaは押下中に保留され、Esc後にチェックが移り、解放後に元の右端とUndoの無効状態を確認した。逆順ではReskia中に要求したJUCEを押下中に保留し、解放後に切り替わった。選択曲線の右端は952→1012デバイス画素へ移り、Controller CurveのUndoが有効になった。1回のUndoで元の曲線に戻ってUndoが無効になった。入力SGPのSHA-256は `be602a8e33c58fd70a12b9d8221a8e984fabeebc3cd65983109c8cd115ab6fe2` で維持した。
