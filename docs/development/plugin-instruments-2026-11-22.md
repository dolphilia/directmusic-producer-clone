# macOS版のVST3とAudio Unit音源

2026-11-22。既存のJUCE 9.0.5に含まれるVST3／AUホスト機能を使い、一つのProjectでPChannelごとにプラグイン音源を割り当てられるようにした。[JUCEのホストAPI](https://docs.juce.com/master/classjuce_1_1AudioPluginFormatManager.html) · [AppleのAudio Unitホスト資料](https://developer.apple.com/documentation/audiotoolbox/hosting-audio-unit-extensions-using-the-auv2-api)

## 設定と保存

`Add-Ins → Plug-in Instruments…` で `Scan` を押す。macOSの標準インストール先にあるVST3と、システムに登録されたAUのMIDIインストゥルメントを一覧にする。画面のPChannel番号は1から始まる。演奏を停止してPChannelと音源を選び、`Assign` で割り当てる。複数PChannelに同じプラグインを割り当てると別々のインスタンスを作る。上限は1 Projectにつき64個。

一覧の `Open Editor` でプラグイン付属の編集画面を開く。専用画面のない音源では使用可能なパラメータをJUCEの汎用画面で表示する。音色の編集後に `Save Project` を実行すると、割り当てとプラグインの状態を `.pro` の拡張RIFFチャンクに保存する。別のMacで開くときは対応する音源をインストールする。保存済み音源が見つからないPChannelは通常のSF2／DLSで鳴らし、一覧に `Unavailable` と表示する。

## 再生と書き出し

Transport、鍵盤試聴、Core MIDIモニターで既存の演奏イベントを割り当て先に届ける。1つのインスタンスは割り当て先のPChannelからMIDIチャンネル1で受信する。BandのGM／GSのBank SelectとProgram Changeは、プラグインの保存済み音色を保持するためそのインスタンスへの配送を省く。MIDI出力とSMF収録には従来どおり配送する。

割り当て済みPChannelのノートはプラグインで鳴る。プラグイン出力はAudioPathの後段にあるメインのステレオミックスに加える。Output StatusのMute／Soloと、演奏WAV収録・範囲WAV書き出しに接続する。範囲WAVは保存状態をコピーした別インスタンスを使用し、途中範囲では先頭から指定位置まで進めて状態を作る。対応するメイン出力はmono／stereo。プラグインのレイテンシー補正、専用のパラメータオートメーション、追加出力バスへの割り当て、プラグイン向けのTransport同期とAudioPathへの個別配線は今後の対象。

## 検証

実行環境はmacOS 15.6.1、Apple M1 Pro。固定JUCEを使うarm64 Releaseを別のビルド先に構成した。テスト用VST3は531 HzのPCMを生成する合成音源、AUv2はmacOSのDLSMusicDevice。PChannel 1と2に割り当て、PChannel 3をGeneralUser GSの対照にした。画面からの選択と割り当て、両形式の編集画面、`.pro` への状態保存、別プロセスでの復元を確認した。

- CTestは155件すべて成功。PChannel 33に対する元音源の抑止、別PChannelの発音、ScoreとLive MIDIのサンプル位置とNote On／Offの対応を回帰試験に追加した。
- 画面で割り当てたProjectをReleaseの別プロセスで読み込み、48 kHzのCore Audio callbackで再生・停止・再演奏した。停止後の最終ブロックのpeakは2回とも0だった。
- 48 kHz・16 bit・ステレオ、96,000フレームの範囲WAVを独立に解析した。PChannel 1の2区間は531 Hz、PChannel 2は同じノートのGeneralUser GS対照と異なるPCMになった。PChannel 3の区間でもPCMを確認した。欠落したVST3のPChannel 1のPCMはGeneralUser GS対照と一致し、PChannel 2はAUで発音を続けた。

AUv3は登録済み音源の列挙と非同期読み込みの経路を実装した。ローカルの合成AUv3はXcodeで構築できたがmacOSに登録できず、AUv3の発音は未検証。スピーカーでの聴取と物理MIDI入力も未検証。

作業コピーとCMake、ビルド、CTest、WAV、Core Audioの診断ログは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/plugin-instruments-2026-11-22/` に置いた。[外部ディスクの開発手順](external-storage.md)
