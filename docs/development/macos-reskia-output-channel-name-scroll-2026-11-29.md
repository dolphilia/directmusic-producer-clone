# Output Statusの改名欄と横スクロール

英語UIのAppKit窓で `Meter Study.pro` を比較した。同じarm64配布候補と同じ入力の別コピーを使い、JUCE描画とReskiaのAppKitバッキングを切り替えた。最初に使った展開候補の実行ファイルSHA-256は `664967edb4fce82301ab8053ee06405e2d4028899fb64d615d3a0393ac41a45d`。入力、ソース、候補のハッシュと再現スクリプト、実機の画像・AX・実行ログは外部ディスクの `scratch/reskia-output-channels.osiEdD/` にある。[先行のメーター照合](macos-reskia-output-synth-status-2026-11-29.md) · [比較候補の記録](macos-reskia-plugin-editors-2026-11-29.md#更新したarm64配布候補)

## PChannel 5の日本語入力

1280 pt・Retina 2倍で再生し、Output StatusのPChannel 5を右クリックして `Edit PChannel Name` を開いた。入力欄の矩形 `(573,423,185,18)`、選択した変換候補「にほんご」の文字列 `(577,425,44,11)`、macOSの候補一覧 `(561,440,244,280)` ptは両方式で一致した。候補と仮入力をEscで取り消し、改名欄を閉じると元のチャンネル名を保持した。

再度改名欄を開き、最初のReturnで「日本語」の変換を確定した。文字列を選択してCommand＋C／Command＋Vで「日本語日本語」にし、Returnでチャンネル名を確定した。設定を引き継いだ別プロセスで、PChannel 5のメーターと改名欄に同じ名前が出た。どちらの方式もProjectの3ファイルは入力と全バイト一致し、改名は試験用のアプリ設定へ保存された。証拠は `aligned-{legacy,direct}/{edit,reopened}/`。

改名欄の文字・選択・キャレットにも共通のReskia入力描画を接続した。ReskiaのAppKitバッキングを選ぶ構成と、共通部品のReskiaを有効にしてAppKitバッキングの切替を切った構成の両方で、入力欄の描画を選べる。[改名欄の実装](../../apps/desktop/src/appearance/OutputStatusToolbar.cpp#L21) · [共通のテキスト入力描画](../../apps/desktop/src/appearance/ProducerLook.cpp#L423)

F2で改名欄を開いてEscで閉じると、元のPChannelにフォーカスが戻らず、続けてF2を押しても欄が開かなかった。両描画方式で再現した。改名欄を閉じる際に、開く前の部品が表示・操作できる状態であればフォーカスを復元するようにした。修正候補の両方式で、EscとReturnの後にPChannel 5へのフォーカス復帰とF2での再表示を確認した。保存した名前 `Keyboard Probe` は開き直した改名欄にも出た。証拠は `keyboard-{legacy,direct}/focus/` と `restored-focus-{legacy,direct}/focus/`。修正を確認した実行ファイルのSHA-256は `a5df4bb5ab9a0f858f366b50787d39fb8b2f8d3e99b9c26abf66b45f778ac84b`。[フォーカスの復元](../../apps/desktop/src/appearance/OutputStatusToolbar.cpp#L278)

## 32チャンネルの横スクロール

比較素材の作業コピーに、元のPChannel 5と10を維持したまま他のPChannelの音符を30件加えた。固定版のフォーマット・音楽ライブラリを使った生成手順は `add-channels.cpp`。元の16音と合わせて46音、32チャンネルを読み込めることを確認した。

900 pt・Retina 2倍のメイン窓で再生して32チャンネルを表示した。停止後、横ホイールで右端まで移動すると、スクロールバーは `(103,163,837,11)` ptのまま値827となり、PChannel 32は `(888,137,51,22)` ptに出た。PChannel 32のクリックでミュートと解除を行い、スクロールバーのつまみを左へ戻すと値0になった。初期位置と左端のPChannel 1は `(103,137,51,22)` ptで一致し、32チャンネルを保持した。対象ファイルは両方式で全バイト一致した。

スクロールバーの比較領域36,828画素では、両方式の枠、つまみの位置とクリック領域が一致し、最大RGB成分差は6だった。画面、スクロール値と操作中・解除後のミュート状態は `full-{legacy,direct}/`、画素比較は `comparison-original.txt`。

## 描画先の記録と更新候補

`PRODUCER_RESKIA_TRACE=1` で、名前が付いた描画領域の実際の出力先を記録する。記録はReskiaのAppKitバッキング、一時画像のReskia描画、JUCEによるReskia画像の合成、JUCE描画を識別する。合成やサーフェス失敗時の既存ログも残る。シーケンストラックの描画も、選択された描画方式と現在の出力先を照合できる。[描画先の記録](../../apps/desktop/src/appearance/ReskiaRaster.cpp) · [シーケンストラック](../../apps/desktop/src/editors/Timeline.cpp#L3967)

通常構成とReskia構成のarm64 ReleaseはCTest各159件成功。署名を確認した更新ZIPのSHA-256は `06a5e2898f12dce7d18db8ca682fe7791f6a06ce9564879d887a4d79da2a16ad`、展開した実行ファイルは `744e4be31fc06629624112580cf3fe2b7336e8c61e43d99aed9e644573097a21`。ソースと入力は `verified-source.sha256` と `materials.sha256` で照合した。

通常の改名操作では、本文・キャレット・キャプションを含む42の描画名、32チャンネルの操作では39の描画名について、AppKitバッキングのReskia描画を記録した。シーケンスの再生位置の下地などは一時画像のReskia描画としても記録された。通常の2試行で観測した経路にはJUCE描画・合成への移行と描画失敗が各0件だった。比較のためAppKitバッキングを無効にした試行では、改名欄のReskia画像をJUCEが合成する経路が記録された。表示した範囲とログは `verified-trace-rename-*`、`verified-trace-many-direct/`、`verified-trace-report.txt`。

同じ更新候補の強制失敗試行では、最初の描画面作成でJUCEへ一度切り替わり、同一プロセスでReskiaへ復帰した。復帰後にF2で名前を変更し、Returnで確定してからF2で開き直した。改名欄のReskia描画と保存した値を確認した。証拠は `verified-recovery-direct/focus/` と `verified-recovery-events.txt`。

同じ候補で、Bandの2件とS1、S2、S3、S4の埋め込み・外部、S5、S6の範囲WAVを、両描画方式で再試験した。18本が以前の受入WAVと全バイト一致し、入力ファイルのハッシュを保持した。確認は `integrated-audio/comparison.json`。Output Statusの試験では実機の再生からメーター表示を確認し、範囲WAVとは別にコールバックの状態を `full-*/populated.state.json` に記録した。[統合音声の入力と基準](macos-reskia-integrated-2026-11-29.md#オフラインwavの統合比較)
