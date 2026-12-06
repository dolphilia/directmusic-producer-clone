# DLS InstrumentとSecondary試聴設定のAppKit窓

Choose DLS InstrumentとSecondary Segment Audition OptionsをAppKit所有にした。DLSの背景と枠、Secondaryの背景とAlignの説明をReskiaで描く。SecondaryのPerformance Boundary欄は共用のAppKit一覧へ接続した。[DLS](../../apps/desktop/src/Main.cpp) · [Secondary](../../apps/desktop/src/appearance/SecondaryToolbar.cpp)

先行は `bf569c2e…`。署名展開候補の実行ファイルは `b7fdf8961ed73f017384c53a3d86d29a628b03fceab1e2dc9580cef03b239473`、ZIPは `cac15e80e9816a9d3cf0b1033c4866f06a380e49e79431d77c00222db3b8bae1`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料216ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-dls-secondary-2026-12-03.tsv)

- DLSは英語2×・日本語1×でOKの枠外リリース、TabとEsc、最後のChooser Tone 12への移動、Patch 52の確定・保存を確認した。候補の別起動でTone 12が復元された。日英と先行の保存BNPのSHA-256は `f156fca1106d7ebfb0f620799d74f9253b4fd2c84e88d60a5525bf3391e20dff`。英語の診断PNGは726×506 px。日本語では背景・枠とボタンの初回失敗から復旧した。
- 選んだ楽器を使う固定素材の0〜6,144 tickを出力した。ステレオ16-bit・48 kHz・192,000フレームのWAVは前回候補の同じ設定と全バイト一致し、編集後のSHA-256は `ad8a8287d2b30dba8ca2f7c3a2fde42f3276226fb8582da9d7100f886ac12cea`。48 kHzのCore AudioでDLSを初回4,752フレーム、再演奏を含め27,936フレーム確認し、両Stop後のピークは0だった。
- Secondaryは英語2×と日本語1×でAlign to Beatを選ぶと開始マーカー欄が無効になり、Escで元の境界へ戻った。Align to BeatとAfter Prepare TimeをOKで確定し、同じ枠で開き直して選択を確認した。日本語の浮動ツールバーでは背景の初回失敗から復旧した。Toolbarの件数は別プロセスでも7に戻り、試験後に画面を2×へ戻した。
