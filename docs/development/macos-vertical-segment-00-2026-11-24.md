# VSEG-00 縦型Segmentの比較基準

2026-11-24（日本時間）。配置案とHTML試作を確認し、縦型の比較用に作業開始時の横型Release、実行入力、図を採取した。トラックの順序は現行の Group・トラック種別・文書内インデックスによる並びを起点にする。選択、Properties、履歴と再生位置をひとつの `Timeline` で扱い、縦型の描画と入力を子コンポーネントに置く。[実施計画](../plans/macos-vertical-segment-plan.md) · [前回の横型統合受入](wgui-17-01-2026-11-21.md)

## 候補と入力

- RTL9210B-CGの実マウント先と書込みを確認し、`build/macos-vertical-segment-release` に固定JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd` から新規構成した。構成、コンパイル、CTest 157件が成功。起動比較用の `Baseline.app` を作業領域へ複製し、実行ファイルのSHA-256は `2bbc75316b6cd9d203be3b1232a64fb959450d8152c4f6897c14364c59ffc7c9`。
- 既存の `Timeline Gestures.pro` と `Producer Research.pro` 一式を外部ディスクのVSEG-00用の入力に複製した。前者はSequence 2 PartとPBend／Expression、後者は多種トラック・和声・Band・Waveと参照を含む。通常Releaseで前者の横型を起動し、1280 × 800 ptおよび900 × 730 ptの内容領域を採取した。[Gesture素材の編集・保存値](reconstruction-gui-timeline-gestures-2026-11-12.md)
- `Vertical Playback.pro` は比較用に生成した。120 BPMで開始し17拍目に105 BPM、4/4、Sequence 2 Part、Band、Expression、有限ループを設定した。0 tickでC4・E4・C3が始まり、低音は10拍持続する。奏者入力・録音素材を含まない。`make-fixture.cpp`、入力と候補のSHA-256、スクリーンショット、構成・コンパイル・CTestログは `local/evidence/vertical-segment/VSEG-00/` から参照できる。

## 横型から引き継ぐ操作

| まとまり | 比較する入口と状態 |
| --- | --- |
| 共通 | Standard Toolbar／View、子窓のフォーカス・最大化、Properties、保存とUndo／Redo、複数文書とPrimary |
| ルーラーと列 | Music Time・Clock Time、編集・再生位置、範囲、ズームとスクロール、拍子Group、Track Header・Flags |
| Sequence／CC | Partの選択・開閉、鍵盤・PChannel・音色メニュー、Snap、挿入とノートの移動・伸縮・選択、CC値・曲線・Reset |
| 参照と時間付きイベント | Tempo・TimeSig・Band、ChordMap・Chord・SignPost・Groove、Style・Pattern、Segment Trigger、Script、Marker、Lyric、Mute、Parameter Control、Wave |

再生追従は、実装上、表示範囲の90%に到達すると再生位置が25%に来るよう表示範囲を移し、始端と終端でスクロールを制限する。縦型のページ送りの比較条件に使う。実発音とページ送りの同時採取はVSEG-01で比較入力を使って引き続き行う。VSEG-00の確認範囲は構成、コンパイル、CTest、起動と画面採取。音響録音・聴取、物理MIDIは未検証。[横型の追従実装](../../apps/desktop/src/editors/Timeline.cpp) · [従来の追従結果](reconstruction-gui-transport-position-2026-11-12.md)
