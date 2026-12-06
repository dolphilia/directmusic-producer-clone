# 単一文書の保存をlibatomicwriteへ接続

2026年12月6日。macOS 15.8.3（24H241、arm64）、固定コミット版の `macos-release`。`Script Audition Proof.pro` の `Scene Controller.spp` を使い、前回の署名済み標準Releaseと今回の署名済み展開候補を比較した。今回の実行ファイルSHA-256は `cee1ecb17ac4c18445fca65758b6a3f52f835617af5c30ac84a748a939de347b`、ZIPは `baa0a422594befb8862f3fda0925cc42b11d5dda2cbd22d39ce5599d24bd1798`。 [前回の標準Release](post-juce-voiceover-pinned-release-2026-12-06.md) · [今回の候補と検証ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-document-save.HBLZQdPg/>)

デスクトップの通常の文書保存は、`Session::saveDocument` を通して `Document::save` に公開処理を渡す。`libatomicwrite` は既存保存と同じ置換モードで一ファイルを公開する。`Document` は公開成功後に保存時点、パス、履歴を更新し、`Session` は準備済みの参照更新を適用する。Projectの一括保存とSegmentのSave Asによる文書コピーは、それぞれの準備・公開・巻戻し処理を使う。 [製品の保存入口](../../apps/desktop/src/Main.cpp) · [Documentの保存](../../modules/project/src/document.cpp) · [Sessionの文書保存](../../modules/project/src/session.cpp)

## 製品の操作

| 操作 | 結果 |
| --- | --- |
| Script Sourceに1行を加えてCommand＋S | 既存の `.spp` に保存。基準と全バイト一致。SHA-256 `838c273364ebb75608b4acd555c61aa17d8a7515e5513a1965c1d45ef19c6542` |
| 別の1行を加え、ファイルと同名のディレクトリを作って保存 | `Is a directory` を表示。ディレクトリの内容、直前の保存済みバイト、編集中の2行目を維持。作業ファイルを回収 |
| 保存先を復元して再試行 | 2行目を保存。基準と全バイト一致。SHA-256 `57b2947a0377a2c43084216b2eec91bf2ad48cdad60160792d4eaac977af77c9` |
| 別フォルダーへSave Asし、新しい `.spp` を別プロセスで開く | 編集した2行を表示。相対参照を元のSegmentとDLSへ解決。旧ファイルと同じProjectの他ファイルを維持。新しいファイルは基準と全バイト一致。SHA-256 `07b83b83d3a04648d2c25ad34ca6c9698dccca4d502f11889f70e20ab2b6bd67` |

全160件の製品CTestが通過した。公開処理が例外を返す場合に、別名保存のパス、dirty状態、保存番号、Redo、参照元の文書が変わらないことを `project_save_as_close` に追加した。既存の履歴と相対参照のテストも通過した。更新候補の233翻訳単位、リンク入力とマップ、シンボル、同梱Mach-OのJUCE GUI依存は0件で、`libatomicwrite` のリンク入力は静的アーカイブだった。 [書き出し結果・CTest・監査](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-document-save.HBLZQdPg/>)

共通の公開処理を使うSMF書き出しも再試験した。`RunningStatus.mid` から新規作成と上書き確認の取消し・再試行を行い、新規と置換後はいずれも前回と同じSHA-256 `9a7b23fed50b55af43717d03e774f3fa19076a8b6965f952340dc168b94a6871` だった。最初の試行で既定フォルダーに新規作成されたファイルは、作成時刻とSHA-256を確認して作業用ディスクへ移した。再試行ではSaveパネルの表示先が試験用フォルダーであることを確認してから確定した。 [SMF再試験](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-document-save.HBLZQdPg/smf/>)
