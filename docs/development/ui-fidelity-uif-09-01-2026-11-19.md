# UIF-09-01　配布候補のクリーンビルドと展開後の起動

UIF-09-01を受け入れた。固定JUCEからarm64 Releaseを新規構成し、CTest 147件が成功した。ローカル署名したZIPを別ディレクトリへ展開し、同じ実行ファイルと署名であることを検証した。展開先から起動し、1280 ptと900 ptの画面、待機中のCore Audio callback、通常終了を確認した。S1〜S6はこの展開済み候補を使う。[配布候補ZIP](../../build/uif-09-01/DirectMusic%20Producer%20macOS%20arm64.zip) · [検証結果](../../local/evidence/ui-fidelity/UIF-09-01/verification.json)

## 来歴と構成

I。作業ツリーの基点は `main` の `4eb821833a48bb37c34deb042c9e6c895f0d994c`。候補にはUIF-08-36までのステージ済み・未ステージ・未追跡のビルド入力が含まれる。構成前に対象229ファイルの内容、パスごとのSHA-256、Gitの状態を採取し、ビルド後に一致を確認した。JUCE 9.0.5はインデックスのgitlinkとクリーンなsubmoduleのHEADが `d60b7a78030661574a615b586d9325ba7a7fa7dd` で一致した。今回、製品ソースへの変更はなかった。[ビルド入力のSHA-256](../../local/evidence/ui-fidelity/UIF-09-01/build-inputs.sha256) · [入力の保存版](../../local/evidence/ui-fidelity/UIF-09-01/build-inputs.tar.gz) · [入力のGit状態](../../local/evidence/ui-fidelity/UIF-09-01/source-status.txt) · [JUCEのgitlink](../../local/evidence/ui-fidelity/UIF-09-01/juce-gitlink.txt)

L。macOS 15.6.1（24G90）、Apple M1 Pro、Xcode 26.2（17C52）、Apple clang 17.0.0、CMake 4.0.1、Ninja 1.13.1を使用した。未使用の `build/uif-09-01` にReleaseを構成した。CMakeのdeployment targetと実行ファイルのMach-O最小OS指定はmacOS 14.0。SDKは26.2。構成、コンパイル、CTestはそれぞれ終了コード0。CTestには `audio-offline` 83件が含まれる。[環境](../../local/evidence/ui-fidelity/UIF-09-01/environment.txt) · [構成ログ](../../local/evidence/ui-fidelity/UIF-09-01/configure.log) · [ビルドログ](../../local/evidence/ui-fidelity/UIF-09-01/build.log) · [CTestログ](../../local/evidence/ui-fidelity/UIF-09-01/ctest.log) · [Mach-O情報](../../local/evidence/ui-fidelity/UIF-09-01/binary.txt)

```sh
cmake --preset macos-release -B build/uif-09-01
cmake --build build/uif-09-01 --parallel 5
ctest --test-dir build/uif-09-01 --output-on-failure
```

## ZIPと展開後の起動

L。ビルド直後のアプリにアドホック署名を施し、`ditto` でZIPを作成した。`unzip -t` で格納データを検査し、`build/uif-09-01/extracted` に展開した。展開前後のバンドル内5ファイルでSHA-256とモードが一致し、両方で `codesign --verify --strict` が成功した。CDHashは `b955775962ba365841b1706d2d69bfa7815d9398`。バンドルIDは `org.producer-reconstruction.desktop`、バージョンは `0.1.0`。実行ファイルの動的リンク先はmacOSのシステムライブラリだった。[梱包手順](../../local/evidence/ui-fidelity/UIF-09-01/package.sh) · [ZIPの検査](../../local/evidence/ui-fidelity/UIF-09-01/zip-integrity.txt) · [展開後の署名検査](../../local/evidence/ui-fidelity/UIF-09-01/extracted-signature-check.txt) · [動的リンク先](../../local/evidence/ui-fidelity/UIF-09-01/dependencies.txt)

| 照合対象 | SHA-256 |
| --- | --- |
| `DirectMusic Producer macOS arm64.zip` | `e2cd1631c0a8268dc8472fa763526bd96ab917d718631319e73421396c29527b` |
| 展開後の `Contents/MacOS/DirectMusic Producer` | `2d354387c9e7ad11c1eafef468cb54728dd80cd9930a1f42222a506924538921` |

L。展開先の実行ファイルを独立した `--ui-settings` で起動し、実行パスをPID 51325で確認した。1280×828 ptの起動画面から右端をドラッグして900×828 ptに縮めた。両幅で空のProject Treeと「For Help, press F1」が表示され、Save FileとPlayは無効だった。⌘Qで終了し、プロセスの消失と終了コード0を確認した。[起動プロセス](../../local/evidence/ui-fidelity/UIF-09-01/startup-process.json) · [1280 ptの画面](../../local/evidence/ui-fidelity/UIF-09-01/startup-wide.jpg) · [900 ptの画面](../../local/evidence/ui-fidelity/UIF-09-01/startup-narrow.jpg) · [終了コード](../../local/evidence/ui-fidelity/UIF-09-01/startup.exit)

MacBook Proのスピーカーを出力先に、48 kHz・256 framesでCore Audio callbackが2,098回から6,961回に進み、処理フレームも537,600から1,782,528に増えた。両幅でTransportは停止し、非ゼロ出力フレームと診断のドロップは0件だった。Developer ID署名・公証、macOS 14での実起動、演奏時のcallback、音響録音・聴取、物理MIDIは未検証。[1280 ptの診断](../../local/evidence/ui-fidelity/UIF-09-01/startup-wide.json) · [900 ptの診断](../../local/evidence/ui-fidelity/UIF-09-01/startup-narrow.json)

S1〜S6の試験前に、リポジトリルートで `shasum -a 256 -c local/evidence/ui-fidelity/UIF-09-01/candidate.sha256` を実行し、展開先の `DirectMusic Producer.app` をケース専用の設定と入力で起動する。次はUIF-09-02で本体、新規Project、文書の保存と別プロセスでの復元を照合する。[候補のSHA-256一覧](../../local/evidence/ui-fidelity/UIF-09-01/candidate.sha256) · [統合試験の順序](../plans/macos-original-gui-refinement-plan.md#uif-09-統合と引継ぎのケース)
