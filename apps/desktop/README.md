# デスクトップアプリ

JUCEアプリの起動、menu、toolbar、Project Tree、内部文書窓、Timeline、Propertiesと、文書・再生エンジンの接続を置く。現在は[原版に近いMac版の先行再構築](../../docs/plans/directmusic-producer-macos-reconstruction-plan.md)を優先し、現代的なInspectorへの置換は後続で扱う。

`producer_desktop`を構築する。現在はFrame、3段toolbar、Project Tree、内部窓、選択に追従するProperties、Segment／Sequence・CC編集、独立したPrimary／Secondary・境界Transition・Transport、Bandの所有窓・Properties・mix編集、DLSのInstrument／Region／sample・loop・envelope・PCM trim／scale・Region管理・試聴、Wave文書・左右別波形・配置と範囲audio export、SMF import／export、Core MIDI機器・録音・monitorとCore Audio発音を接続した段階。その他の既知RIFF文書は保持して開けるが、専用editorは順次実装する。音楽モデルや保存処理そのものは`modules/`に置く。

起動と診断引数は[開発環境](../../docs/development/building.md)、鍵盤範囲・移調とDLSモニターの確認範囲は[実装記録](../../docs/development/reconstruction-r4-band-monitor-2026-11-11.md)を参照する。

依存方向は[リポジトリ構成](../../docs/architecture/repository-layout.md)を参照する。
