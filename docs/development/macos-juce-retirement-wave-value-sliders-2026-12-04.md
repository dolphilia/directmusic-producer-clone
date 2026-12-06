# Wave配置・Track・Partの音量とピッチのスライダー

Wave配置の再生設定とWave Track・Wave Partの減衰を、値・ドラッグ・キー・ホイールとAXを管理するアプリ側コンポーネントへ移した。従来のReskiaの目盛りとつまみを使い、4 ptのインセット、表示値、編集コマンドを維持した。Waveのタブ内容に当てるLookAndFeelからスライダー用サブクラスを外した。[Waveの入力と配置](../../apps/desktop/src/editors/WaveEditor.cpp) · [スライダーの実装](../../apps/desktop/src/appearance/PropertySlider.cpp)

署名済みarm64展開候補は `74bd570985d3290dd5395efe538c207beda8de4eed903b651d832b0bec73a8eb`、ZIPは `efac88d6eea569007845f20ad2859884986db5d596a90e8091a4fe90560241c8`。標準160件と比較159件のCTestが通過した。標準の製品オブジェクトで継承する旧メニューの参照元は1翻訳単位。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-wave-value-sliders-signed.ayyPRr/) · [外付け保管台帳](../../local/external-storage/juce-retirement-wave-value-sliders-2026-12-04.tsv)

日本語1×でWave配置の音量をドラッグして −6.15 dBにした。左矢印で −6.16 dB、右矢印で −6.15 dB、ホイールで −6.21 dBになり、Tabで対応する数値入力へ移動した。6状態のAXと146,640画素は先行と一致した。同じ表示器で1×と2×を往復し、描画と値の保持を確認した。[画像・AX・フォーカス](../../local/juce-retirement-dec01/appkit-wave-value-sliders-proof.ib5djt/comparison.txt) · [操作](../../local/juce-retirement-dec01/appkit-wave-value-sliders-proof.ib5djt/verified-wave-direct/edit/)

Wave配置 −6.15 dB、Wave TrackとWave Partの各 −26.34 dBで保存し、別起動で照合した。独立RIFF検査で差分は `waih`、`wath`、`waph` の減衰値に限られた。保存SGPは先行と全バイト一致し、SHA-256は `92467c6c4520de5d53d1e806adbfefad02da15039ec592824d4a3cb8d26d6794`。[独立RIFF検査](../../local/juce-retirement-dec01/appkit-wave-value-sliders-proof.ib5djt/riff-comparison.json) · [別起動](../../local/juce-retirement-dec01/appkit-wave-value-sliders-proof.ib5djt/verified-wave-direct/reopened/)
