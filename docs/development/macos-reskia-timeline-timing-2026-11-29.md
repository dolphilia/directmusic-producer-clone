# 横TimelineのTempoとTimeSig

行の背景・選択範囲、トラック名、拍線、イベント、スクロール時の文脈ラベルを、TempoとTimeSigの行ごとにReskiaで描く。TimeSigの拍線は対象トラックの拍子、Tempoは共通ルーラーの拍線と従来のセル分割を使う。編集、丸め、保存とオーディオのコードを共通の入力経路で比較した。[描画コード](../../apps/desktop/src/editors/Timeline.cpp) · [拍子境界](wgui-10-04-2026-11-20.md) · [Tempoの入力と同時刻](wgui-10-05-2026-11-20.md)

通常構成とReskia構成でarm64 Releaseをビルドし、CTestは各159件成功した。署名済み候補の実行ファイルSHA-256は `0eda0ee6be7dc78fbb4fa83a63b829b21114038d0bb138e159331aa74fb8fb86`。英語・1280 pt・Retina 2倍のAppKit窓で、`Tempo Study.pro` と `Meter Study.pro` の作業コピーを各方式に分けた。入力の `Tempo Boundary.sgp` は `274b9ae10a74828c59c057cb11b79f0430fabd3ff938d24c8f54986a784bf946`。入力・候補・ソースのハッシュ、操作、画像・AX、保存と監視ログは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-timeline-timing.L6fi9l/` にある。

- Tempo行の同じ拍にある96.50と120.00をCycle Temposで切り替えた。101.234の入力をEscで取り消し、Tabで111.75を確定した。Undoでもう一度Cycleし、120.00を確認した。Redo後に保存したSGPは両方式で全バイト一致した。
- TimeSigの先頭を4/4から3/4にする入力を一度取り消し、再入力して確定した。Undoで4/4、Redoと別起動で3/4を確認した。独立したRIFF読取で、6/8の境界は9,216→6,912 tick、2つのTempoは4,141／4,142 tickへ再配置され、値は96.50／111.75のまま保存された。ノート・CC・Bandの対象チャンクは一致した。別起動でCycle後の111.75は2:3:302だった。両方式で保存したSGPのSHA-256は `3336f0b839ff3698106d711ae00bb71198594dd45030a9d3ee0e70bb66edec29`。
- `Meter Groups` では同じ編集位置9,408 tickでGroup 1の6/8・3分割とGroup 2の5/8・2分割をそれぞれ開いた。Clock表示を加えて水平スクロールし、表示始点10,361 tickと編集位置が両方式で一致した。3つの入力Segmentは無変更だった。

Tempo行の横罫線4,528画素と選択面の比較領域384画素は一致した。TimeSigのグループ別の選択面は最大3、罫線の比較範囲は最大1の色チャンネル差だった。斜体のTempo文字とスクロール後の薄いラベルにも輪郭差があった。候補のログは最初のTiming行を `Timeline TimeSig row` として出力した。後続候補ではTempoとTimeSigの呼び出しを分け、両方を個別にログで確認できるようにした。画素の測定範囲と結果は `pixels.json`、独立読取は `verified.json`。

保存したSegmentを別起動で通常再生し、両方式の48 kHz Core Audioで、境界後の実効111.75 BPMとピーク0.0262394を確認した。停止までの経路・外部コールバック欠落は0。別プロセスの診断で0〜12,288 tickを書き出した48 kHz・16-bitステレオ402,801フレームのWAVは全バイト一致した。SHA-256は `da239ff90b5292731182ae4558c2473da8b630be0bad95a5305374239afa0819`。各方式の `audio/range.wav` と `audio/export.log` に保存した。
