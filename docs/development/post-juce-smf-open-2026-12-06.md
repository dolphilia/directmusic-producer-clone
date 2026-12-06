# SMF Openを主窓の非同期シートへ移行

2026年12月6日。macOS 15.8.3（24H241、arm64）、主窓1280 pt、2×。退役完了Releaseと移行Releaseを新規展開し、主窓の通常のMIDI Importコマンドで `RunningStatus.mid` を読み込んだ。日本語UIでは、同じ入力を日本語名のフォルダーとファイルに置いた。 [段階1b](../plans/macos-post-juce-integration-plan.md#32-非同期ファイルダイアログ)

- 基準候補のモーダルパネルと移行候補の親付きシートで、Esc後は文書が増えず、選択していた `Meter Study` 行にフォーカスが戻った。再試行では、パネル内の移動欄でCommand＋Aとパス入力を行い、対象を確定した。英語の「Import Standard MIDI File」と日本語の「標準MIDIファイルを読み込み」を照合した。
- 両候補で読み込み通知と新しいSegmentを確認した。通常の `Export MIDI File...` の取消しで出力が残らず、再試行で書き出した3本は全バイト一致した。出力SHA-256は `9a7b23fed50b55af43717d03e774f3fa19076a8b6965f952340dc168b94a6871`。
- 移行候補の実窓では、再度のImport起動操作に対して同じ親窓にシートが一つだけあることを確認した。親閉鎖、重複要求の拒否、通知前の破棄と遅延通知の抑止は独立接続試験で照合した。製品のコールバックは結果のパスをコピーし、主窓・Project・アクティブな文書を照合してから既存のMIDI Importを呼ぶ。
- 修正前の候補は読み込み通知の直後、ポインターが編集面へ入ると例外で終了した。AppKitのマウス進入・移動イベントからクリック回数を読まないようにし、英語と日本語で読み込み通知と書き出しまで再試験した。 [例外ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-smf-open.cmyRMV65/pre-fix-pointer-exception.log>)

Producerの基点は `c51de81a4cf996d872fc3115bc3b7c44b9949aab`、使用した製品差分のSHA-256は `eb75036a979020f082f963acbed72b3e673b21208b4fef8080bb8103422a76b9`。作業用 `libfiledialogbridge` の23ファイルは `ca2bfdd4f68456f46bd47460666d4f96877b86b6` と一致し、ソース一式のSHA-256は `2281c1eacd2f248f9db783532068079811f6e73776843cf8712314afbbab7c65`。Debug、Release、coreのみの構成を生成し、Releaseの全CTest 160件と独立接続8件が通過した。製品は `libfiledialogbridge.a` を静的リンクした。

受入候補の署名済みZIPのSHA-256は `08129e8cf56e7a638d42c1e4bd4d87b414c59dbe4c62d1389a1c72cc471d97d3`、展開実行ファイルは `140f03f17ba3591fb42a5a04edc066621c0b0278c6d8c3f0ed9d5c59e6d53e2a`。Reskiaのバイト列は退役完了候補と一致した。いずれも署名を検証した。 [署名済み候補・操作・出力・ソース](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-smf-open.cmyRMV65/>)
