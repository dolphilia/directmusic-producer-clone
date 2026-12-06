# SMF書き出しの公開処理をlibatomicwriteへ移行

2026年12月6日。macOS 15.8.3（24H241、arm64）、APFSの外部作業ディスクで検証した。`RunningStatus.mid` から作成したSegmentを使い、製品の `Export MIDI File...` で新規作成・置換・取消しを照合した。基準候補は通常のOpenから読み込み、移行候補は同じ入力を起動時に読み込んでExportを比較した。 [段階1c](../plans/macos-post-juce-integration-plan.md#33-単一ファイルのアトミック保存) · [SMF Openの受入](post-juce-smf-open-2026-12-06.md)

- Saveパネルの取消しで出力が残らず、再試行で1本作成した。既存ファイルを用意した試行では、上書き確認の取消し後に既存のバイト列を保ち、再試行でReplaceを選ぶと書き出しが完了した。出力先にはSMF 1本だけが残った。
- 新規と置換の2経路で、退役完了候補と全バイトが一致した。出力SHA-256は `9a7b23fed50b55af43717d03e774f3fa19076a8b6965f952340dc168b94a6871`、モードはどちらの候補も `0600`。 [基準の操作と出力](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-smf-atomic.cmyRMV65/baseline-atomic-en/>) · [移行候補の操作と出力](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-smf-atomic.cmyRMV65/atomic-atomic-en-export-only/>)
- Saveパネルで承認された既存エントリは置換し、新規先には排他的に公開する。演奏収録との衝突確認は既存経路を使う。公開後の掃除が失敗した場合は最終ファイルを読んで出力バイトと照合する。書込み・同期・公開の障害、排他作成の競合、シンボリックリンクと掃除はライブラリの単体・障害注入試験で確認し、インストール済みのパッケージ利用試験を含め21件が通過した。製品操作ではアプリからの取消しと再試行を検証した。 [ライブラリのCTest](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-smf-atomic.cmyRMV65/atomic-standalone-ctest.log>)

Producerの基点は `c51de81a4cf996d872fc3115bc3b7c44b9949aab`、使用した製品差分のSHA-256は `554269a96cb04cc9e0b0fd8fe1e01cb942819a3cb3f8afa4b44ba967643dd341`。作業用 `libatomicwrite` の20ファイルは `4734689a52a70d4824df1109a0f5e381080f875f` と一致し、ソース一式のSHA-256は `427ab7425be5570e058758102a5e33d207adbc197fd5c04859c32f8a8b71da98`。Releaseの全CTest 160件が通過した。製品は `libatomicwrite.a` を静的リンクし、動的依存に同ライブラリは現れなかった。

新規展開した候補の実行ファイルSHA-256は `3bcd759a11da37fc63da373afd7cf5f9f3f9f840b7201281d1064ce5ea244989`、署名済みZIPは `9fd25140edd992e725f1e4e304ba4a3c5f2b4875727cabea42a161c551c700f0`。後続候補で単一文書の保存を接続し、SMFを書き出し直した。WAV、収録、Projectの複数ファイル保存は後続の比較対象。 [署名済み候補・操作・出力・ソース](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-smf-atomic.cmyRMV65/>) · [単一文書保存とSMF再試験](post-juce-document-save-2026-12-06.md)
