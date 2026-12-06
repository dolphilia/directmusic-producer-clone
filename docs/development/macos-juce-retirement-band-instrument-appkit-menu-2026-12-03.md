# TimelineとPropertiesの音色メニューのAppKit提示

TimelineのPartとPChannel Propertiesから開く音色メニューを、共用AppKitパネルへ移した。GM・GSの階層、ドラムセットとOther DLSの項目は既存の音色データから作る。選択時は、開いた時点の文書・PChannelかを照合して既存の割当処理を呼ぶ。従来どおり、下位階層でEscを押すと音色メニュー全体を閉じる。[音色メニューと割当](../../apps/desktop/src/editors/BandInstruments.cpp) · [Propertiesの入口](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済みarm64展開実行ファイルのSHA-256は `74356ba7e84c745ef786637f62a23a46a5627bd32f8b556ae638a6fbb79c56fa`、ZIPは `21987b025897a2619663857ca0f6fbf3abd5197689ad183ca413f0d2a8eadf18`。標準ReleaseのCTest 160件と比較構成159件が通過した。比較は `21e1eaa5…`。[候補のハッシュ](../../local/juce-retirement-dec01/band-instrument-appkit-menu-signed.uCladg/sha256)

- `Band Study.pro` のPChannel 1でOrgan階層を展開して取消し、再表示してOrgan 2を確定した。Propertiesの英語2×と日本語1×、横Timelineの英語2×で、Undo／Redoと別起動後のOrgan 2を照合した。診断PNGを採取し、日本語1×で初回描画障害から復旧した。独立RIFF検査で `bins` のpatchを16→17と確認し、保存SGPは4試行で同じ `c092fd97956401843cb3b10648522762fcdfe229470543c9c8c7d6595c974e67` だった。[Properties](../../local/juce-retirement-dec01/appkit-band-instrument-appkit-proof.9sHsOqS2/properties-candidate/) · [日本語と復旧](../../local/juce-retirement-dec01/appkit-band-instrument-appkit-proof.9sHsOqS2/properties-candidate-ja1/) · [Timeline](../../local/juce-retirement-dec01/appkit-band-instrument-appkit-proof.9sHsOqS2/timeline-candidate/)
- 保存Projectの0〜6,144 tickを書き出した48 kHz・16 bit・ステレオ192,000フレームは先行と全バイト一致した。SHA-256は `50d53ee60065b0fa5e430edcc644489a26a7726bbb042427b41d064539a4f730`。別起動の48 kHz Core Audioは両候補で非ゼロ130,779フレーム、自然終了後は無音で、音声欠落は0件だった。ドラムセットの選択とOther DLSからの割当は、他のBand・DLSの受入と合わせて追試する。[WAVとCore Audio](../../local/juce-retirement-dec01/appkit-band-instrument-appkit-proof.9sHsOqS2/curve-properties-type-audio/report.json)

署名済み展開候補と操作・音声の記録をCT2000X8に保管し、全ファイルのハッシュと展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-band-instrument-appkit-menu-2026-12-03.tsv)
