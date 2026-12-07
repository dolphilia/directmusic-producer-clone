# 0011 HALionの既定音源にProject単位の共有ラックを使う

2026年12月8日。macOS版でHALionを既定音源に選ぶと、ProjectにVST3インスタンスを1つ作り、個別割り当てのないPChannel 1〜16をポートAの同じ番号へ送る。アプリ設定を新規Projectの既定値にし、保存済みProjectでは保存したプラグイン識別子、配線、Multiを復元する。Band内の音色参照はProjectの音源設定と併せて保存し、明示的なDLSと個別プラグインの指定を優先する。[実装計画](../plans/macos-halion-default-synthesizer-plan.md) · [共有ラック](../../apps/desktop/src/playback/PluginRack.cpp)

HALion 7を工場音色の分類検索と演奏中の切替の基準にする。音色一覧はMediaBayのローカル索引を読み取り専用で参照し、ライブラリ識別子を使ってHALion 7のLuaローダーへ要求する。曲中の切替にはポートBの準備済みスロットを使い、元のスロットで保持音の解放を続ける。エフェクト構成はHALionのエディターに保存し、曲中のオートメーションは公開名とVST3 IDを確認して配送する。[音色選択](../development/halion-band-program-browser-2026-12-07.md) · [エフェクト](../development/halion-mixer-2026-12-07.md)

HALion Sonic 7は、GM Modeとユーザーが確認した番号・名前の対応、または単体VST3 Programファイルを使う。単体ファイルはVST3の対象ユニットを選択して読み込み、元のユニット選択を復元する。公開VST3のProgram Listに工場音色名は見つからず、Luaによる工場音色の直接ロードを実機で確認できた製品はHALion 7だった。[公式SDKとJUCEの実機比較](../development/halion-vst3-sdk-juce-2026-12-07.md)
