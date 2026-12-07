# HALion 7の標準音源接続

2026-12-07。macOS arm64 Release、JUCE 9.0.5、HALion 7 VST3 7.5.10.1206を使用した。[標準音源の計画](../plans/macos-halion-default-synthesizer-plan.md)

## 標準音源とProject

`MIDI/Performance Options` の `Default Synthesizer` に `HALion 7 (VST3)` を追加した。音源指定が保存されていないProjectはアプリの設定を使う。設定を保存したProjectの `pvst` では、既定HALionの識別情報、配線、全体状態を一つのエントリーとして扱う。既定HALionがある場合にバージョン3を使い、従来の単独割当と共有割当に対応するバージョン1と2も読める。空いているPChannel 1〜16をポートAの同じ番号へ配線する。個別のプラグイン割当を優先し、BandがDLSを指定した音は従来のサンプラーで演奏する。PChannel 17以降は既存の配線と標準フォールバックを使う。[設定とProjectの接続](../../apps/desktop/src/Main.cpp) · [保存形式とMIDI配線](../../apps/desktop/src/playback/PluginRack.cpp)

新規状態では、演奏用スロットを空け、B1に制御Programを置いた全体プリセットから始める。プリセットには自作のLuaと、Processor側コールバックが動作するための初期Synth Zoneが入る。GMピアノとキットの識別子は、現在のMediaBayからSonic SelectionのProgramとして読み取り専用で解決する。HALionが要求の処理を返してから、準備した音源をラックに接続する。制御用プリセットにはピアノ、キットなどの工場音色や録音素材を同梱していない。[Luaソース](../../apps/desktop/assets/HalionLoader.lua) · [Mac側の要求処理](../../apps/desktop/src/appearance/PluginInstruments.cpp)

## 実機で切り分けた条件

- HALionエディターからLuaを直接呼ぶと、要求ファイルを開き、同じGMピアノをA1・A2・A16へ割り当てられた。初期Program Tableの各行には空きに見える行にもProgramオブジェクトが返るため、ピアノとキットには専用の行33と34を使う。
- B1のLuaだけを残して保存したプリセットは、別プロセスのVST3ホストで要求パラメーターを公開したが、値を送っても割り当て応答とPCMを得られなかった。B1にサンプルを使わないSynth Zoneを加えた状態では、同じ要求経路からA16のピアノとA10のキットそれぞれで `assigned.vstpreset` を受け取り、ステレオPCMを得た。ピアノの左／右ピークは0.134／0.128、キットは0.326／0.325。独立ホストでのノート送信は要求から約5.7秒後とした。この値は試験の待機条件。[パラメーターのProcessorコールバック](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/defineParameter.html) · [先行の独立ホスト検証](halion-7-factory-selection-2026-12-07.md)
- 初回の製品試験では、HALionの初期化中にSteinbergのMediaBayクライアントがmacOSのホスト名解決を待つスタックを観測した。これは要求ファイルの読み込みや、準備済み音源のPlayから発音までの計測と区別する。

## Releaseでの確認

- 通常の設定画面でGeneralUser GSからHALion 7を選び、取消し後にGeneralUser GSが選択されたままであることを確認した。改めて適用してProjectを保存し、同じアプリ設定から作った新規Projectも保存した。両ファイルにHALion 7の状態が一つずつあり、PChannel 1〜16とA1〜A16が対応した。
- 音源指定のない既存ProjectをHALion 7を既定値とするプロセスで開き、再生・停止・再演奏した。GUIで保存したProjectを、アプリの既定値がGeneralUser GSの別プロセスでも演奏した。48 kHzのCore Audio callbackで最初の再生はどちらも有信号28,659フレーム、再演奏を含む合計57,318フレーム、ピーク0.18764、各停止後のピーク0。SoundFont／DLSの有信号フレームは0だった。物理出力の録音・聴取は未実施。
- 保存したProjectを別起動して0〜3,072 tickをWAVへ書き出した。48 kHz、16 bit、2ch、96,000フレーム。先頭で絶対値8 LSBを超えた位置は42フレームで、0、0.5、1、1.5秒からの各100 msに信号を確認した。
- 試験プロセスからだけHALionのVST3バンドルを読み取れない状態にして、音源が利用できない旨の診断とWAV出力の中止を確認した。Projectは同じSHA-256を保った。制限を適用しない別プロセスで同じファイルを開くと、最初の再生で有信号28,659フレームと従来と同じピークを得た。
- 全CTest 161件が通過。追加した回帰条件は、既定音源に対する明示的割当の優先、DLSと既定HALionの同時演奏、16chの配線と保存、同じ音高のNote Off、CC64、Mute、レイヤー停止のチャンネル分離を照合する。[回帰テスト](../../tests/plugin_rack_tests.cpp)

現時点で自動準備する音色は、A10のGMキットと、他の演奏用スロットのGMピアノ。BandとSequenceの音色ブラウザー、曲中のBank／Programに応じた音色選択、切替先の先読みは以降の段階で扱う。

検証資料22点をCT2000X8に保管し、作業コピーとハッシュを照合した。[Project、PCM、再起動・欠落復旧のログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-default-2026-12-07.7drdkiEk) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-default-2026-12-07.7drdkiEk/SHA256SUMS)
