# 横TimelineのSegment TriggerとScript Routineを直接描画

2026-11-30。英語1280 pt・Retina 2×。先行展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作は各アドホック署名済みarm64 ZIPを空の場所へ展開し、署名検証後に起動した。 `Timed Event Proof.pro`（`1f9fc20149560abb8563d9fcd02f5291c316c143789b0848ef8a901bafd281fa`）、`Trigger Score.sgp`（`e2f2724e0698949d4d6176e31061df712c9fc744778624d07c014daefa2970f3`）、UI設定（`a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`）を候補ごとの作業コピーに複製した。両候補でAppKit窓・Reskiaのエディター・部品を有効にし、試作は `PRODUCER_NATIVE_TRIGGER_ROW=1`、Script試験では `PRODUCER_NATIVE_SCRIPT_ROW=1` も有効にした。同じMacの音声デバイスを切り離した診断条件で比較した。[既存の操作とPCM照合](reconstruction-gui-timed-events-2026-11-12.md) · [音声デバイスの診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

| 対象 | 試作の実行ファイルSHA-256 | ZIP SHA-256 |
| --- | --- | --- |
| Segment Trigger | `96d0f67200210cacdfe16349a121388eb8a31ddfa4ac5863b1b4e0d291de2bf2` | `52ca539c1d09d9f01450c46486c33f7e67cf56c499c7c34a45d77154b4a61dae` |
| Script Routine | `176b54b894a4876f0e77fe520613b6dabba17083616f6f5948b38850b73238c6` | `d1e892a0d9d862361937be5a0244a9601ea35b8cd981b3f136e375c2483fc5fd` |

専用NSViewは拍線・文字・セル、選択と同拍の候補、継承ラベルを描く。編集規則は既存のデータを参照し、各ドロップダウンとPropertiesを既存ホストで操作した。先行候補と試作の初回保存で、Script Trackの `trkh` のグループが `1` から `0xffffffff` へ揃った。編集後のUndoはこの正規化済み保存（`a3fc1f25d1ac8230b0e1b1f35b94307473c4f9a5b9a143c9b6ed96d31ff36ede`）と全バイト一致した。[トラックの編集と描画](../../apps/desktop/src/editors/Timeline.cpp)

- **Segment Trigger。** `(343,220)` ptからF11を押し、Child Pulse、Secondary、Start Time 1:2:192、Belongs To 1:2を確認した。BoundaryのBeatを選択した一覧をEscで閉じ、続けてBarlineに変更した。保存、Undo／Redo、別起動で同じ参照とBarlineを復元した。独立RIFF読取で `sgih` の物理960・論理768 tickを保持し、`playFlags` だけを `0x1080`→`0x2080` に変更した。両候補の保存SGPは `10a4efd425a34bde414114e16a2965194e2fb48e10b0f32a624e6658032f5e00`。
- **Script Routine。** `(463,485)` ptからF11を押し、Cue ScriptのSound、Start Time 2:3:96、Belongs To 2:2を確認した。Routine一覧をEscで閉じ、At Time StampからBefore Time Stampへ変更した。Undo／Redo・保存・別起動後に同じRoutineと配送を確認した。独立RIFF読取で `scrh` の物理4704・論理3840 tickを保持し、Timingだけが4→2へ変化した。両候補の保存SGPは `81dec9476c58728684c66c041c64e7241789fc7314fa80c389f4221b864eceec`。
- **通常画面と専用PNG。** Trigger行の24,360画素で基準1,972、選択・確定・別起動1,982画素にRGB差があり、比較した罫線と選択面に差はなかった。Script行の21,420画素で基準・Redo各494、選択・確定各1,349、別起動1,316画素に差があった。比較した選択塗りは一致し、選択中の罫線の採取領域に最大61画素の差を記録した。別起動の専用PNGはTriggerが `17a1b0c15a63fd72619a5dcb28031f16693be376229f749dcb83ec9ed7592368`、Scriptが `84a3714ae9de81cb300bad246c1df5a7c778d8a9a38dce8fa3e1913fad453858`。

0〜6144 tickの範囲WAVは48 kHz・ステレオ192,000フレーム。各段階で先行候補と試作は全バイト一致した。入力は `b8e04c0f7913cd0b22f31083f54c103420bcf661f30bf720d774848fad143e1b`、Trigger変更後は `d2cc11bcf3727150ab718e275631e14b614d2b79df103f56711cdd988dfe8e85`、Scriptの配送変更後は `16b9713bbc70a0adbaac080fb84555a2e1b359d5d9a6487fd046163854f5cacb`。通常起動でのCore Audio、同拍の複数イベント・範囲選択、物理時刻方式のスクロール、参照欠落の表示を引き継ぐ。

Reskia Releaseの全160 CTestと、Triggerまでの互換Releaseの159件が成功した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-trigger-row/`、`native-script-row/`、`trigger-row-tests/`、`script-lane-tests/`。
