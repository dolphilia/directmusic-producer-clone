# Project TreeとWave文書タブの文字幅をReskiaで計測

標準のProject TreeとWave文書のタブで、配置にも描画と同じReskiaの書体とサイズを使う。Treeの行末余白、タブの間隔、追加コンポーネントの幅、タブの最小・最大幅は従来の計算を使う。[Project Tree](../../apps/desktop/src/Main.cpp) · [プロパティのタブ](../../apps/desktop/src/appearance/ProducerLook.cpp)

署名済みarm64展開候補 `b89f0228d55fbc47a29f99a6f7b2887b11e6cca39fa64df39d9598def5900915`。ZIPは `a45db9f8d93fd8f38c3117c2c7ab948d230ad3622e6bc7e979c0971a713fd74e`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-reskia-width-metrics-signed.wGGgZQ/) · [外付け保管台帳](../../local/external-storage/juce-retirement-reskia-width-metrics-2026-12-04.tsv)

英語2×の `S3 Study.pro` で横・縦スクロールと元の位置への復帰を照合した。長い行の左上の座標は先行と同じ `(49,583)`→`(-344,583)`→`(-344,373)`→`(49,583)` ptだった。Wave文書では英語2×の広い状態のタブ配置と狭い状態の項目を先行と照合した。日英で狭い一覧からReturnで再生設定、マウスでバリエーションを選び、選択印の移動、Escでの取消し、拡幅後に一覧ボタンが消えることを確認した。日本語1×ではタブ面の初回描画失敗から復旧することも確認した。[Tree・Wave文書の日英記録](../../local/juce-retirement-dec01/appkit-reskia-width-metrics-proof.UEQmQh/)
