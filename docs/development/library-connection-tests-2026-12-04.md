# 自作Cライブラリの接続試験

2026年12月4日。JUCE退役作業と並行して実行できるよう、`apps/library-connection-tests/` にmacOS向けの独立したCMakeプロジェクトを構成した。4ライブラリを固定コミットから静的リンクし、既存の `windowhost` 試作を共通のAppKitホストとして使う。取得には既存のソースチェックアウトを使用した。 [ビルド手順](../../apps/library-connection-tests/README.md) · [固定コミット](../../apps/library-connection-tests/CMakeLists.txt)

macOS 15.8.3 arm64、AppleClang 17で、配備下限をmacOS 14に指定してビルドした。外部ディスクの `build/library-connection-tests-2026-12-04/` のReleaseと `build/library-connection-tests-asan-2026-12-04/` のASan／UBSan構成で、CTestが各4件成功した。サニタイザ構成は `detect_leaks=0` で実行した。

| ライブラリ | 確認した接続 |
| --- | --- |
| `libatomicwrite` | 試験用の日本語パスへ新規保存し、既存ファイルを分割書き込みとRIFFヘッダーの差し替えで更新した。公開直前は旧内容、公開後は新内容とバイト単位で一致した。取消しと新規作成の競合の後は既存ファイルを保持し、一時ディレクトリを空にして削除できた。 |
| `libfileclipboard` | macOSの一般クリップボードに対し、コンテキストを作成し、変更トークンとファイル形式の有無をAPIから取得した。 |
| `libfiledialogbridge` | `windowhost` の透明な親窓でOpenを予約し、重複要求の拒否と非同期取消しを照合した。同じ親でSaveを予約してから親を閉鎖し、メインスレッドでパスのない取消し通知が一度だけ届くことと、その通知中にリクエストを破棄できることを確認した。 |
| `libimebridge` | `windowhost` の内容ビューにAppKitバックエンドを接続し、非アクティブな窓への遅延入力によって文書バッファが変化しないことを確認した。コンテキストの破棄後に入力コンテキストが無効になることも照合した。 |

今回の自動試験は、ダイアログの表示予約まで、クリップボードのファイル形式照会まで、IMEの非アクティブ時までを対象とした。実ファイル選択からの読込・保存、Finderでコピーしたパスの受け渡し、キーウィンドウでのIMEの確定、製品の入口への接続は後続。試験は製品のProjectファイルから独立したRIFFデータを使う。 [試験コード](../../apps/library-connection-tests/macos_connections.m) · [保存試験](../../apps/library-connection-tests/atomic_save.c)
