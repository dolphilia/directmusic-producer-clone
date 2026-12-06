# 共用Reskiaメニューの文字幅

共用Reskiaメニューの項目幅を、項目を描くものと同じReskiaの `Font::caption` で測る。候補の最小幅、ショートカット側の余白、区切りと行の高さは既存の寸法を使う。標準のメニュー面では日本語用の文字高もJUCEの `Font` を生成せずに求める。[幅計算](../../apps/desktop/src/appearance/ProducerLook.cpp) · [メニューの入口](../../apps/desktop/src/appearance/NativePopupMenuLook.h)

署名済みarm64展開実行ファイルのSHA-256は `46b657756fc4c5d317f20ef729aaeb6cb50b635e1bf8a2374fc409d9630fda21`。ZIPは `93b221c176094d146399292be4f35484141caaa557eea8473371fdf8fb6dd87a`。標準160件と比較構成159件のCTest、保管先の署名、パッケージ253件・実行資料322件を確認した。[保管台帳](../../local/external-storage/juce-retirement-reskia-menu-layout-2026-12-03.tsv)

- 英語2×でChordの親・Keep Constant、WAV収録の音源一覧、Band Propertiesの楽器で親・Organを開いた。採取した37項目のAX座標と幅・高さ、および3点の診断PNGが変更前後で一致した。日英のChordでFunctionalityとHide from Chord Rhythm、BandでOrgan 2の履歴・保存と別起動を再試験し、SGPが先行と一致した。[比較記録](../../local/juce-retirement-dec01/appkit-menu-layout-proof.b7Bqu2/comparison.json)
- 日本語1×で3種類の初回失敗から復旧した。WAV収録では長い「オーディオパスのファイル出力」の行と音源チェックを照合し、日英のMix Outputの48 kHz収録をメニューから取り消した。[日本語WAV収録](../../local/juce-retirement-dec01/appkit-menu-layout-proof.b7Bqu2/capture-ja1/) · [日本語Band](../../local/juce-retirement-dec01/appkit-menu-layout-proof.b7Bqu2/band-ja1-embedded/) · [日本語Chord](../../local/juce-retirement-dec01/appkit-menu-layout-proof.b7Bqu2/chord-ja1/)
