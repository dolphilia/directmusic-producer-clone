# R6-03 Container と ToolGraph の編集・再生

`New Files` から Container と ToolGraph を作成する。Project は独立文書を `.cop`／`.tgp` に保存する。`Assign to Primary` で Segment にコピーし、Project Tree の子項目から編集する。`Assign to AudioPath` では独立 AudioPath または Primary に埋め込んだ AudioPath を選ぶ。コピーと元の文書はそれぞれ編集・保存できる。

## Container

- **D／L**。DMCN の `conh`、`LIST cosl/cobl`、`coba`、`cobh` を用いる。文書本体の RIFF を埋め込むか、クラス・GUID・名前・ファイル名を `LIST DMRF` に保持する。alias、Keep、No Loads、Runtime membership を編集できる。既存の Producer 固有の Project association や未知チャンクは保持する。新規参照はネイティブの DMRF で保存する。[DirectMusic SDK の Container Form](https://documentation.help/DirectMusic/containerform.htm)・[Windows 版の Container 契約](../../legacy/windows/docs/analysis/container-contract.md)
- **D／I**。`Resolve` で参照先を確認し、`Embed Copy` で選択した参照先の現在の版を取り込む。`Play Alias` は Segment の Start から独立して試聴する。alias は ASCII の大小を同一視し、それ以外は文字列の完全一致を使う。同じ名前の複数候補があると診断する。参照は Project で開いている同一クラス・GUID の文書を優先し、その後に Container の保存場所を基準とするファイルを検査する。[DirectMusic SDK の EnumObject](https://documentation.help/DirectMusic/idirectmusiccontainer8enumobject.htm)
- **I**。再生準備は必要な依存先を、演奏中の Segment の Container、親 Segment の Container、試聴元 Container の順に探す。対応する参照は DLS、Wave、SegmentRef、Style／Motif。取得したファイルは WAV の上書き防止対象にも入れる。オブジェクトを必要時に解決する方式を採用した。Keep／No Loads／Runtime membership は RIFF に保持する。Windows Loader の自動プリロード、Keep の寿命制御、Runtime membership を反映するパッケージ書き出しは後続の範囲となる。

## ToolGraph

- **D／L**。DMTG の `LIST toll` に DMTL を保存する。組み込み Velocity Tool の追加、PChannel、0〜1 のゲイン、並べ替え、削除を編集できる。順序を編集すると `tolh` の index を更新する。PChannel 編集時は配列より後ろの拡張バイトを保持する。既存の他クラスは格納データを保持し、再生準備で処理対象外として通知する。[Windows 版の ToolGraph 契約](../../legacy/windows/docs/analysis/tool-graph-contract.md)・[Windows 版の Velocity Tool](../../legacy/windows/src/producer/source_tools.cpp)
- **D／L／I**。Note On を Segment、AudioPath の順に処理し、各 Graph の保存順でベロシティにゲインを適用する。PChannel 欄の空欄は全 PChannel として扱う。Segment と AudioPath の Parameter Control のアドレスをステージ・クラス・PChannel・出現順で解決する。埋め込みエディターは順序や PChannel の変更に合わせて既存の対象を更新し、対象が失われる編集を診断する。新しい Velocity カーブは従来通り Param Track から追加する。任意 COM Tool と Performance 段の ToolGraph は未実装。[DirectMusic SDK のメッセージ処理順](https://documentation.help/DirectMusic/overviewofaudiodataflow.htm)・[DirectMusic SDK の GetObjectInPath](https://documentation.help/DirectMusic/idirectmusicsegmentstate8getobjectinpath.htm)

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各110件、core ASan／UBSan 109件が成功した。オフライン音声54件。追加した `container_toolgraph` は alias の重複・欠落、埋め込み DLS、使用時の外部ファイル解決と出力先の保護、Tool 順と拡張バイト、Undo／Redo、カーブの対象維持を検査した。
- Release GUI で Container の作成、Segment の参照、DLS の埋め込み、alias と Keep／No Loads の編集、独立 ToolGraph の作成と Primary への割当を行った。Primary の ToolGraph だけを並べ替え、別プロセスで復元した。独立 RIFF 解析で alias、GUID、参照／埋め込み、フラグ、PChannel と2つの Graph の独立した順序を確認した。再読込と書き出しの前後で Project と4文書の SHA-256 が一致した。
- 48 kHz の Core Audio callback で、入力ベロシティ52にゲイン0.50→0.63を適用すると16、順序を逆にすると17になり、別々の DLS Region が選ばれた。Primary の出力ピークは順に0.00242025と0.00771401。再読込後の Primary と alias 試聴はともに0.00771401で、alias の発音は48,000フレーム。全96,000フレームの WAV と、GUI で出力した48,000フレームの範囲 WAV は対応区間でバイト差0だった。検査コードとログは `local/evidence/r6-container-toolgraph/` にある。

スピーカー出力の録音・聴取と Windows 原版の動的比較は未実施。次の S5 では Script、AudioPath Send、時間付き Track を同じ Project で組み合わせる。
