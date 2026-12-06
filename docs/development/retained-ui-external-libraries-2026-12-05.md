# 保持型UI試作と外部ライブラリの接続

2026年12月5日、macOS 15.8.3（24H241、arm64）で実施。対象はProducerの独立試作 `apps/retained-ui-prototype`。

## 接続した範囲

- 外部 `libwindowhost` のインストール済みCMakeパッケージを使用し、主窓・親付き浮動窓の作成、ドック／浮動の切替、サイズ・倍率の取得、浮動窓の閉鎖要求と取消し・承認を照合した。
- 外部 `libuicomponents` の `widgets` と `core` で **Dock Tree** ボタンを動かした。描画命令はAppKit描画アダプターで表示し、マウス・Space・AX操作が同じドック復帰コマンドを実行する。親子メニューは試作のCコアで管理する。
- 通常面とメニュー面を一つの `UiFrame` から描画し、両方の画像が揃うまで新しい配置の入力・AXを公開しない。サイズ・倍率が同じ場合は直前の画像を残し、操作を停止する。寸法が変わった場合は画像とメニューを撤去し、ポインター捕捉を解除する。初回の通常面、同じサイズのメニュー面、リサイズ中のメニュー面に失敗を注入し、各経路で回復を確認した。
- Treeを浮動窓へ移した後、同じ行の座標に旧窓と現窓から右クリックを送った。現窓からのイベントでメニューが開き、付け替え前のAX要素は失効した。

## 使用したソースとビルド

両ライブラリの初期作業ツリーはコミット前だったため、外部ディスク上の `scratch/retained-ui-external-2026-12-05.zWDmJ6/` にソース一式を複製した。リポジトリごとの相対パスとファイルSHA-256を列挙したマニフェストのSHA-256を以下に示す。

| 対象 | マニフェストのSHA-256 |
| --- | --- |
| `libwindowhost.sha256` | `d1d30d79935a57e4dc503a31b1a43babb0ad32c51b613374e541d7e49a46f58b` |
| `libuicomponents.sha256` | `d17d33daab35440fc1cccbcaf9ab1278e1434b4fcc1131d651121dbbf6860bd5` |

Clayは `b25a31c1a152915cd7dd6796e6592273e5a10aac`。Reskiaのヘッダーは手元の `b7e15639ead362c657bc63224b20539c536ae0b5` を使用し、既存CPUビルドのdylib（SHA-256 `5e9075b1ab3a0c1e3146657a2452bbba851fab225726787a265373db671dd10e`）へリンクした。

出力先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/build/retained-ui-external-2026-12-05.zWDmJ6/`。各ライブラリを `cmake -S <ソース> -B <ビルド先> -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=<出力先>/install` で構成し、ビルドとCTestの後で `cmake --install <ビルド先>` を実行した。Producer側はデモの構成に `-DRETAINED_UI_EXTERNAL_LIBRARIES=ON` と `-DCMAKE_PREFIX_PATH=<出力先>/install` を指定した。 [デモのビルド手順](../../apps/retained-ui-prototype/README.md)

| 検証 | CTest |
| --- | --- |
| `libwindowhost` Release（Cの寿命管理、AppKit、インストール先からの利用を含む） | 3/3 |
| `libuicomponents` Release、インストール先からのC／C++利用 | 6/6、2/2 |
| Producer独立試作の外部パッケージ版Release、従来構成Release | 各2/2 |
| Producer独立試作の外部パッケージ版ASan／UBSan | 2/2 |

ASan／UBSanの計測対象はProducer独立試作のコード。リンクした外部ライブラリはRelease版で、リーク検出は無効。macOSの二窓試験はAppKitの実ウィンドウと合成イベントを用いた。前面での手操作、VoiceOverでの読み上げ、異なる倍率の実モニター間、製品画面、他OSは未確認。
