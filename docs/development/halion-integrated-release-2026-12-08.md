# HALion 7とHALion Sonic 7の統合検証

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。標準音源設定、BandのProgram参照、演奏中の切替、エフェクト、保存と別起動を組み合わせて確認した。[実装計画](../plans/macos-halion-default-synthesizer-plan.md) · [採用した共有ラック](../decisions/0011-halion-default-instrument.md)

## HALion 7

独立した検証用Projectに16パートを配置した。1〜16の順で各パートを鳴らし、PChannel 10のキットを対照のノートなしWAVと比較した。4秒のBand境界でPChannel 1をGMピアノから `All Bars` に切り替え、境界前のピアノを保持した。AUX FX 1のReverbとパート別Sendを含むMultiを保存し、SequenceのCC91と、`Reverb.Mix` に割り当てたCC102を3.375秒で変更した。[AUXとオートメーションの対照試験](halion-mixer-2026-12-07.md)

- 全区間7秒と、3.875秒からの範囲を48 kHz・16 bit・ステレオで書き出した。16パートの各発音区間のRMSは1,568〜3,765 LSB。ドラムノートを省いた対照との最大差は12,567 LSBだった。
- Sequenceの鍵盤と共通の試聴処理をReleaseの診断から起動した。PChannel 1の曲頭とBand切替後のCore Audio callbackピークは0.086／0.303。保存後に切替位置の6,144 tickから再生すると、起動計測で2.334秒に音源準備、2.340秒にTransport開始、2.358秒に最初の有信号callbackを確認した。初回に16パートを準備した試行ではTransport開始が10.81秒だった。
- 保存済みProjectの全区間出力を繰り返した。オルガンは試行ごとに波形の位相と振幅に差が出たため、発音位置と倍音強度を使って範囲WAVと照合した。保存直後の書き出しの初期試行で、VST3が公開パラメーターの変更を通知した後、名前の再確認前にCCを適用しようとして中止した。書き出しをワーカーで実行し、再確認が進行中ならそのCCの位置で短時間待つようにした。ライブのCore Audio callbackには待機を入れていない。
- 試験プロセスからだけHALion 7のプラグインを読み取れなくした条件と、Bandの工場音色参照を解決できない条件を別々に実行した。それぞれ理由を表示し、WAVを公開しなかった。プラグインを使える状態に戻す、または試験用の音色参照を元に戻すと同じProjectで書き出せた。Projectの `.pro` のSHA-256を照合した。同じSequenceを既定GeneralUser GSのProjectでも書き出せた。[標準音源設定のGUIと回帰](halion-default-synthesizer-2026-12-07.md)

## HALion Sonic 7

`Default Synthesizer` に `HALion Sonic 7 (VST3)` を追加した。共有ラックの16パートとProjectの保存をHALion 7と共用する。既存のSonicの共有割り当てを保存したProjectも読める。

1. `Plug-in Instruments → Open Editor` でSonicのGM Modeを有効にするか、準備済みMultiを読み込む。
2. `GM Sound Names…` に `Factory GM` を入力すると、MediaBayから工場GMの128件の名前が入る。SonicでGM番号を割り当てたユーザー音色は `127=My Organ` のように登録できる。
3. BandとSequenceの `HALion Programs…` でGM名を選ぶか、`Open Preset File…` でSonicの単体 `.vstpreset` を選ぶ。SonicのMIDI ch 10はGMキットに使う。同じSegmentの同一パートで単体Programを使う場合は、Band間で同じProgramを使う。ラック全体のMultiはPlug-in Instrumentsから扱う。

単体ファイルは `IUnitInfo::getUnitByBus` と `selectUnit` で対象を指定し、コンポーネントの `IProgramListData::setProgramData` に渡す。成功コードを確認してから元の選択に戻す。GMを使うパートはProgram Change用パラメーターで切り替える。検証用のGM ModeのMultiを使い、PChannel 16でGM Drawbar Organと単体の `All Bars` をそれぞれピアノと比較した。別のPChannel 1のピアノとPChannel 10のキットは同じ発音を維持した。単体ファイルを取り除いた条件では対象名を含む診断を表示した。[VST3のAPI比較](halion-vst3-sdk-juce-2026-12-07.md#スロットを選んで単体音色を読み込む)

Project未指定の既定音源設定からSonicが初期化されることを確認した。保存後のWAVではピアノとキットの対照差が最初の発音区間で最大1 LSBだった。単体オルガンの第6・第8倍音は最強倍音の13〜35%で、GMオルガン対照は各0.1%未満だった。単体オルガンの保存前後で、第1〜16倍音の振幅の類似度は2つの音高で0.938／0.915だった。

SonicでGM外の工場音色を使う経路は、Sonic側でGM番号を割り当てるか、単体ファイルを用意する方式まで確認した。MediaBayの工場音色IDから直接ロードする方式はHALion 7で確認済み。Sonicのロード状態の照合は開始準備と復元を対象とし、同一パートの単体ファイルを演奏中に入れ替える経路は検証範囲外とした。[SonicのGM Modeの先行試験](halion-sonic-gm-band-2026-12-07.md)

## 検証範囲と資料

最終候補Releaseの全CTest 161件が通過した。統合Projectの操作と音声照合にはReleaseの診断入口と、同じ保存形式で作った試験Projectを使用した。画面操作ツールのタイムアウトにより、最終候補のSonicのブラウザーをマウスで選択する試行は完了していない。HALion 7の設定、BandおよびSequenceのブラウザーは先行段階でGUIから確認した。物理出力の録音・聴取は実施していない。[HALion 7のブラウザーのGUI受入](halion-band-program-browser-2026-12-07.md)

Project、比較WAV、Core Audio診断、再現スクリプトを外部アーカイブに保管し、152ファイルのSHA-256を照合した。[16パートの試験Project](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-integrated-release-1AdEWB/integrated/Test.pro) · [PCMの測定値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-integrated-release-1AdEWB/verified-integration.json) · [全CTestのログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-integrated-release-1AdEWB/ctest-final.log) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-integrated-release-1AdEWB/SHA256SUMS)
