# LinuxのWaylandとAT-SPIの接続試験

2026年12月7日。外部作業ディスクに用意したDebian 13 x86_64ゲストで、Cの描画先とアクセシビリティ接続を検証した。QEMUは10.0.12、コンパイラはGCC 14.2、コンポジターはWeston 14.0.2、外部クライアントはlibatspi 2.56.2。両ライブラリの変更は `local/integration-libraries/` にある。 [環境とログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-linux-wayland-atspi.hl4KHd/>)

## Waylandの部分提示

`libuisurface` に、既存の `wl_surface` へ `wl_shm` のARGB8888を提示するCバックエンドを追加した。コンポジターから解放通知が届いたバッファを再使用し、各バッファに蓄積した変更矩形をコピーする。サーフェスのロール、configureへの応答、倍率とviewport、フレームのスケジュールは呼び出し元が管理する。

| 試験 | 確認した結果 |
| --- | --- |
| Waylandクライアント・サーバー | 1.25×で全面、2回の部分更新、解放待ち後の再試行、変更範囲外の画素保持、リサイズと着脱を確認した。 |
| 独立したWeston | 320 × 200 ptのXDG窓で400 × 250 pxを全面提示した。32 × 16 ptの変更に対して `(40, 30, 40, 20)` のバッファ座標をWestonへ送り、全面と部分更新の両方でフレームコールバックが返った。 |
| パッケージ | 移設したパッケージをCのみの別プロジェクトから利用し、Wayland試験を再実行した。 |

WaylandのCTest 2件と、同じ2件のASan／UBSan試験が通過した。 [プロトコルログと実行素材](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-linux-wayland-atspi.hl4KHd/>)

## 別プロセスからのAT-SPI

`libaccessibilitybridge` に、AccessKitから配送される操作を `eventfd` でUIスレッドへ渡すCバックエンドを追加した。別スレッドに初回のツリーを渡し、各操作は配送時に生存しているID、可視性、有効状態と対応操作を再確認する。

AccessKit C 0.23.0のLinux版では、無効な項目がAT-SPIで有効と報告された。修正を含む公式の0.23.2をLinuxの固定版とし、公式ZIPとLinux x86／x64のヘッダー・静的ライブラリのハッシュを照合した。0.23.2のx64版で、外部クライアントがTreeの行とウィンドウ内矩形を取得し、無効項目に実行操作がなく有効・操作可能の状態も付かないことを確認した。続けてチェックを切り替え、子メニューの選択後に元の行へフォーカスが戻った。CTest 3件、同じ3件のASan／UBSan試験、移設したパッケージのC利用試験が通過した。 [公式配布版](https://github.com/AccessKit/accesskit-c/releases/tag/0.23.2) · [無効状態の修正](https://github.com/AccessKit/accesskit/pull/788) · [試験ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-linux-wayland-atspi.hl4KHd/linux-sanitizers.log>)

Linuxではスタンドアロンの提示と外部AT-SPIを照合した。Producer製品の接続と同一画面での回帰はmacOSで進めている。Windows 11の独立デモの実行には、試験用VMのサインインが必要。 [デスクトップ全体の受入](../plans/desktop-c-platform-libraries-plan.md#producerでの最初の受入)
