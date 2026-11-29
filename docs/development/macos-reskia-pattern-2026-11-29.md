# 内蔵PatternのピアノロールをReskiaで描画

横表示Segmentの内蔵PatternとStyleのPattern／Motifで共用する `PatternRoll` の描画をReskiaのCPUラスタへ接続した。既存の鍵盤、グリッド、音符、重なり模様、選択と操作中の表示を同じ座標計算で描く。入力、文書と履歴の処理は共通。試作構成の起動時に `PRODUCER_RESKIA_EDITORS=0` または `=1` を指定して比較する。[移行計画](../plans/macos-reskia-rendering-migration-plan.md)

## 候補と入力

証拠は外部ディスクの `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/pattern-roll/`。arm64 Release試作候補の実行ファイル SHA-256 は `539ade10634a9f9fe33555827026e0e49b73ca82187cfa7281ee82faf8cd9633`。WGUI-14-01の `inputs/` から `Part Study.pro` と参照3件を複製した。入力 `ColorStudy.sgp` の SHA-256 は `bdc1ed94c861b4e7a458e612a962b589ebde0af8a5e76c37d0db27a6fa17a32b`。保存後の両SGPは `b49fbeae6c5115022a34cdb98491d3407962cecf67f9b2640ddaa20657a41599` で一致した。 [基準のPatternと表示番号](wgui-14-01-2026-11-20.md)

## 実機GUI、保存と別起動

900×595 pt・日本語・Retina実機で、開いた直後のColorStudyの上段PChannel 11を使用した。ウィンドウを前面にして、左端の青い音符を選択すると上下の共有表示に選択色が反映された。ウィンドウ全体の2倍画像で `(560,665)` から `(584,644)` へドラッグ。両方式でPattern Piano Rollへフォーカスが入り、変更済みになった。Undoで変更済みマークが消え、Redoで戻り、［ファイルを保存］で確定した。

別プロセスで両方のProjectを開き直した。同じPatternが表示され、移動した音符を確認できた。RIFFの独立解析では最初の音符だけがGrid 1から3、tick 192から576、MIDI 60から61に変わった。長さ191 tick、Velocity 100、Variation 1と残り5音、Part参照とPChannel 11／12が一致した。Projectファイルの差は、更新した参照の `filh` に入る個別の保存時刻だった。

同じ候補で採った900×595 px画像では、変更前と別起動後の比較で、上段の青い音符270 pxの座標がそれぞれ一致した。グリッド領域は変更前に全画素が一致。別起動後の差は9 px、各色チャンネル最大1だった。鍵盤側の差は文字付近の61 pxに収まった。描画面の作成失敗を強制すると、ログにJUCEへのフォールバックが出て、基準の画像と全バイト一致した。

## 構築、CTest、音声

通常構成とReskia試作構成のarm64 Releaseを構築し、CTestは各159/159。別起動後のProjectを `--document-audio-probe` で再生・Stop・再演奏した。両方式とも内蔵出力48 kHzで初回の非ゼロ7,069 frames、合計14,138 frames、最大ピーク0.0721978、Stop後のピーク0。出力音の録音と聴取はこの比較の対象外。

## StyleのPatternとMotif

同じ候補でR5の `Two Patterns.stp` を別々に開き、一覧のQuiet CopyからPart 4 / Relativeのピアノロールを表示した。Retinaの2倍画像で上の音符を `(880,492)` から `(928,515)` へドラッグし、両方式でUndo／Redoして保存した。保存済みSTPの SHA-256 は双方 `bf2954fd964e38a9d807153e51945f09b6c3d634743e6ddabe4f9af3801dd91c`。独立解析では対象音符のGrid 6→7、Music Value 0x5200→0x520f、長さ384 tickとVariation 2の維持を確認した。他のPartとPattern参照は変化しなかった。両方式で別プロセスから同じPartを開き直し、移動後の音符を表示した。さらにStyle一覧のLayer Motifを開いてPartを展開し、ピアノロールとフォーカス先を確認した。証拠は `style-juce/`、`style-reskia/` と `style-audit.log`。

## CCレーンと折りたたみ時の要約

別の候補で、Segment内蔵Patternのトラック見出し、切り替え点、CCレーン、折りたたみ時の音符要約をReskiaへ接続した。Motifのタイムラインと折りたたみ時の要約も同じ試作設定で描く。証拠は `pattern-track-cc/`。候補SHA-256は `d6b5892e687b64987efdebec9c2eb1f09e20024fd44d99837a3a9638434e5dfa`、入力はWGUI-14-02の `inputs/gui/CC Study.pro` と参照一式。入力 `Single.sgp` は `779c1c682c0e08ae8f941ec86fe83d11dcdfbbba42bd2d8725e28ca24ef45bcf`。 [CCの既存受入](wgui-14-02-2026-11-20.md)

- 1280×760 pt・Retina実機でVariation 2を加え、上側のピッチベンドを選択した。Propertiesの終点を6144→6143へ変更し、Undo／Redoして保存した。Patternを折りたたむと1音の要約線が出て、UndoでCCレーンまで復帰した。同じレーンでOption+Returnから `(823,920)` → `(855,861)` をドラッグして曲線を追加し、Undo／Redoと保存を確認した。座標は2倍のウィンドウ画像に基づく。
- 保存SGPは両方式で全バイト一致し、SHA-256は `2ff2933c093a20fbd83fe9554a48b007f53620b5a8b56807a24f970d398add52`。RIFFの独立検査では既存曲線の終点14336→14335のみの変更と、tick 4496・長さ512・Variation 1／2の新規曲線を確認した。音符は全件維持された。別起動の1280×760 px画像でCCレーンを比較し、青の内部866 pxが一致、しきい値で検出した59 pxに差があった。グラデーションも含む比較の数値は `cc-audit.json` に保存した。
- 900×595 pt・RetinaでStyleのLayer Motifを開き、拍子・コード・要約線・位置線の表示、展開後のピアノロール、再度折りたたんだ状態を両方式で照合した。両STPは無変更。新しい描画を使ったことは `motif-reskia/runtime.log` で確認した。
- 通常構成と試作構成のarm64 ReleaseとCTest各159件が成功。48 kHzのCore AudioではDLSの発音・停止・再演奏を両方式で確認し、最大ピークは同じ。時間指定で途中停止する試験では確認できたDLSフレーム数に差があり、`audio.json` に残した。全6秒の範囲を書き出した48 kHzステレオWAVは両方式で全バイト一致した。SHA-256は `1816c70ffcc84990dc918f39448d704f3ffa89eb9e76b3cbfcbfd248925fb2e0`。

## Variation Choicesの格子と互換表

内蔵Patternの互換格子と行選択ボタン、外部Styleの互換表の行とセルを `PRODUCER_RESKIA_EDITORS` の比較切替につないだ。JUCE窓、日本語、1280×760 ptの作業領域、Retina 2倍で、同じ展開候補を両方式で起動した。通常構成と試作構成のarm64 Releaseをビルドし、CTestは各159件成功した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/variation-rendering/`。署名を検証したZIPのSHA-256は `22c44e624251c2c5f8ed4923d6572c5195fdfa773181740e0eb3d3605c557edd`、展開実行ファイルは `74dd724da12b642fdd166260a1033425d6c183c99f5698fc5e6bed94f196b079`。

- WGUI-14-04のProject一式を別々に複製した。 `Variation Study.pro` のTreeから `ConvertRows.sgp` を開き、PatternのVariation Choicesで行1の `I` をクリックした。両方式でUndo／Redo、保存を確認した。入力のSHA-256は `31a875928623717731ab837c30d85cfae302d0151a87d827badb4840f4702c34`、両SGPの保存後は `5f3a830693b5f6c01b65c4e4d18051dbd1f33e30422dfc8dc3e8430f1196d727` で全バイト一致した。独立したRIFF解析で `prth` の行1だけが `0x4fffffff` から `0x4ffffffe` に変わり、他の48個のリーフチャンクは一致した。[元の内蔵Patternの受入](wgui-14-04-2026-11-20.md)
- WGUI-07-01の `Style Repeat Study.pro` のコピーを開き、Treeから `Random Row Style.stp`、一覧からOne Pattern、続いてVariation Choicesを選んだ。行1の `M I` をクリックしてUndo／Redo、保存を確認した。入力のSHA-256は `f1377b0c45937b61a6262a08bdfc94e374da6d668a7d037b48d299cfba1af1ed`、両STPの保存後は `147e970062cbeea8fcbb977d03da4d09444cdb93149f3b58c100dd868ad57874` で全バイト一致した。 `prth` の行1だけが `0xffffffff` から `0x7ffffffe` に変わり、他の15個のリーフチャンクは一致した。[元の外部Styleの受入](wgui-07-01-2026-11-20.md)
- 同じ候補の署名と実行ファイルのハッシュを確認したローカルコピーで、両方式とも別プロセスを起動し、保存済みSGPとSTPをTreeから開き直した。内蔵Patternの `I` セルの解除、Styleの空欄になった `M I` セルと表示値 `7ffffffe` を確認した。採取画像は4試行の `reopened-window.png`。2倍画像の比較では内蔵格子の境界75画素が一致した。文字の輪郭、チェック印のアンチエイリアスと、無効セルの点模様に差がある。JUCEは点模様を補間し、Reskiaは論理座標の点を2×2デバイス画素で表示した。両方式で同じセルを操作でき、格子の位置・寸法と無効行の区別を保持した。比較範囲と画素数は `reopened-pixels.json`、保存値は `riff-comparison.json` を参照。
