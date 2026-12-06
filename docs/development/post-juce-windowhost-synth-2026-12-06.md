# 浮動Synth Statusをlibwindowhostへ移行

2026年12月6日。macOS 15.8.3（24H241、arm64）。先行検証で使ったDLS付きの `Meter Study.pro` を複製し、退役完了候補と移行候補を英語1280 pt・2×、日本語900 pt・1×で比較した。 [段階2の手順](../plans/macos-post-juce-integration-plan.md#41-windowhost-を製品で使える境界にする) · [DLS素材の来歴と先行受入](macos-juce-retirement-native-synth-palette-2026-12-04.md)

- ドックから分離したパレットは、親窓の最小化で画面から消え、復元すると同じ位置に戻った。主窓で再生・Stop、浮動側でResetを操作した。閉じるボタンから主窓にフォーカスが戻った。
- タイトルから56 pt右・65 pt上へドラッグし、Escで移動を取り消した。タイトルのダブルクリックでドックへ戻し、再び浮動化して別プロセスで復元した。両言語・両候補で画面位置 `(401, 913)`、サイズ737×55 ptだった。
- 48 kHzのCore Audio callbackでDLSのレンダリング、Stop後のピーク0、Reset後のピークVoices 0を確認した。処理期限超過と外部コールバック欠落は両候補で0件。各Projectと素材は操作前後でバイト一致した。倍率は1台のディスプレイの設定を切り替えて比較した。 [英語2×](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-windowhost-synth.GkTjZPhy/candidate-parent-en/>) · [日本語1×](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-windowhost-synth.GkTjZPhy/candidate-parent-ja-settings/>)

作業用 `libwindowhost` にAppKitの既存親窓を受け取るパレット作成と、AppKit座標での位置指定を追加した。親窓の最小化・復元と閉鎖はAppKit通知で追跡する。製品はライブラリが貸し出す内容ビューへ既存の表示と入力を載せ、ドック、移動、設定保存に製品の既存経路を使う。ライブラリ単体の寿命・AppKit窓・パッケージ利用の3件と、製品Releaseの全CTest 160件が通過した。リンクコマンドで `libwindowhost.a` を確認した。

Producerの基点は `c51de81a4cf996d872fc3115bc3b7c44b9949aab`、製品差分のSHA-256は `0ef31b54e50409fb3a24be6256467795c1688a21541beaa15d5306781a6f85f4`。ライブラリの初期コミットは `715fbd7a3bcc98846324550fcf8963c4aa4fd43a`、変更を含むソース一式は `dcca9bd16ae795d3a90dd353484056430535c612e07a6c73a047090ea200f6de`。受入候補の署名済み展開実行ファイルは `eed59497e735ac036e5a83753349447aecb5b13d909a3c6363f071090e51a018`、ZIPは `da46386ade84b78c04ffe5b22a8e89b7e349fb4bae48833e42fdb4ed36ae9bf6`。 [署名済み候補・操作記録・ソース](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-windowhost-synth.GkTjZPhy/>)
