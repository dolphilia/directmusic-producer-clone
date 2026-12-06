# ウィンドウ管理Cライブラリの独立試作

2026年12月4日。試作を `apps/window-host-prototype/` に追加した。静的ライブラリ `windowhost` と、AppKitをC APIから利用する二窓デモを単独でビルドする。JUCE描画退役中のデスクトップアプリと保持型UIの試作は、このプロジェクトを参照していない。

公開C APIが窓の親子関係、閉鎖要求、サイズと倍率、キーウィンドウ状態を扱う。macOS実装は `NSWindow` と `NSPanel` を管理し、ホストへ内容ビューとシートの提示先を貸し出す。閉鎖を保留する間は親と子のCハンドルを保持し、承認時は子から閉じる。確認シートと取消し後の入力欄へのフォーカス復元はデモ側で行う。

## 実行結果

macOS 15.8.3／arm64、AppleClang 17.0.0、CMake 4.5.1。ビルド先の実体を `df -P` で確認した。ビルド手順は [試作README](../../apps/window-host-prototype/README.md) に記載した。

| 検証 | 結果 |
| --- | --- |
| Release | Cを `-Wall -Wextra -Wpedantic -Werror` でコンパイル。`libwindowhost.a`、デモアプリ、二つの試験実行ファイルを生成。デモの動的依存は `otool -L` でOSのライブラリのみと確認した。 |
| CTest | `window_host_lifecycle` 1件成功。親窓の表示・非表示・最小化への追従、倍率変更の通知、保留中の要求の重複、取消し・古いIDの拒否・即時応答、子からの閉鎖とハンドルの破棄を代替バックエンドで確認。ASan／UBSan構成でも同じ1件が成功。 |
| AppKit | 透明なウィンドウでネイティブの親子関係の着脱、`performClose:` による保留・取消し・再要求・承認、親を閉じたときの補助窓の閉鎖を確認。内容領域の取得値は560 × 320 pt、1120 × 640 px、2.0倍。 |

Release成果物は `/Volumes/RTL9210B-CG/directmusic-producer-clone/build/window-host-prototype-2026-12-04/` にある。今回の実機確認は一つの表示倍率での計測とAppKitのイベント検証まで。確認シートの手操作とフォーカス復元、複数モニター間の倍率切替、Windows／Linuxバックエンドは今回の検証範囲外。
