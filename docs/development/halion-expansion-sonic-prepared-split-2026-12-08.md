# Sonic 7の追加出力と途中再生の準備

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion Sonic 7 VST3 7.5.10.1206。基準はProducer `82a4cac7`。統合受入で作った4小節のProjectを使い、PChannel 1は第3小節でGMピアノからGMオルガンへ変更、PChannel 2は単体Program、PChannel 10はGMキット。HS MainとHS Out 2を分割書き出しに使用した。[統合受入の記録](halion-expansion-release-acceptance-2026-12-08.md)

## 保存済みの開始音色

同じSlotで曲中の音色を切り替える計画では、演奏中のProgram ChangeやCCを含まないMultiを保持する。旧版はScoreがまだ発音していない時点で途中開始のGM音色を準備しても、保存には準備前のMultiを使っていた。このProjectでは第3小節から演奏して保存しても `PreparedSonicGmSound` に曲頭の **[GM 001] Acoustic Grand Piano** が記録され、次回も同じ位置でGM音色の読み込み待ちが生じた。

修正版は、空きSlotを使わず、現在のラックに演奏イベントが届く前に開始音色が準備できた場合に、保持するMultiをその時点の状態に更新する。試聴・エディター編集・演奏中の状態は取り込まない。曲中の切替に使う空きSlotがある場合は、今までどおりそのSlotを準備する前のMultiを保存する。[準備結果を保存する処理](../../apps/desktop/src/appearance/PluginInstruments.cpp)

同じ場所に同じProjectと単体Programを置き、最初に曲頭を準備して保存した状態から両版を起動した。第3小節の6,144 tickから再生して保存し、別プロセスで同じ位置を指定して開き直した。数字は各条件1回の実測値。

| 別起動後の条件 | Playから初音 | ラック準備完了から初音 | 保存されたPChannel 1の準備情報 |
| --- | ---: | ---: | --- |
| 旧版で第3小節の再生を保存 | 10.035秒 | 5.032秒 | GM 001 |
| 修正版で第3小節の再生を保存 | 4.057秒 | 32 ms | GM 017 |
| 修正版で同じ保存ファイルを曲頭から開始 | 12.031秒 | 5.841秒 | 保存時はGM 017 |

修正版の第3小節の初音は、旧版のオルガンの倍音強度と0.998の類似度で一致した。曲頭に戻した試行では、準備後のピアノのPCMも曲頭の対照と一致した。Playから初音までの数字には、MediaBayの確認と音源ラックの復元に要した時間を含む。[保存情報とCore Audioの照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-prepared-start.u560edpF/verified.json)

別の試行では、第3小節にカーソルを置いた停止中の画面から **プロジェクトを保存** を選んだ。演奏を始める前にGM 017が保存され、開き直した後の初音までの時間はPlayから7.089秒、ラック準備完了から57 msだった。[保存前の画面の状態](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-prepared-start.u560edpF/gui-before-play/before-save-ax.txt) · [別起動の計測](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-prepared-start.u560edpF/gui-before-play/reopen.json)

## 曲頭の待ち時間の追試

以前の計測に使った曲を同じ48 kHzで開き、曲頭の **[GM 017] Drawbar Organ** とPChannel 2の単体Programを準備した。各条件を同じReleaseで5回ずつ実行した。Core Audioに出た初音で第5倍音の比率がすべて0.015未満になり、ピアノの対照は約0.198だった。[以前の比較条件](halion-expansion-sonic-start-2026-12-08.md)

| Playの条件 | 起動からProjectを開くまでの中央値 | Projectを開いてからラック準備完了までの中央値 | PlayからTransport開始までの中央値 | Playから初音までの中央値（最小〜最大） |
| --- | ---: | ---: | ---: | ---: |
| Projectを開いてすぐ | 283 ms | 5.216秒 | 10.764秒 | 10.764秒（10.136〜11.503秒） |
| ラック準備完了から6秒後 | 312 ms | 5.095秒 | 14.3 ms | 14.3 ms（8.8〜17.4 ms） |
| 準備後に保存し、別起動ですぐ | 275 ms | 4.974秒 | 10.514秒 | 10.514秒（10.290〜11.169秒） |

準備後のPlayは中央値1秒以内の受入条件を満たした。曲中に空きSlotを使う今回の曲では、保存時に一時的な音色を入れる前のMultiを保持する。保存後に開き直した試行では、単体Programの準備情報が残り、GM音色の準備が再度入った。空きSlotを使わない構成での途中開始の結果は前節に記載した。[5回ずつの測定と初音の倍音](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-release-timing.CD9yLrPa/timing-verified.json)

## 追加出力と短い間隔のBand切替

固定Steinberg SDKの独立ホストで、Sonicの既定状態とHS Out 2を配線したMultiを照会した。既定状態ではMIDI 1〜16の `IComponent::getRoutingInfo` がMainを返した。同じ版のSonicに配線済みMultiを復元すると、全16チャンネルで `kNotImplemented` になった。 `IUnitInfo::getUnitByBus` の音声出力照会もユニットを返さず、公開パラメーターに出力先を選ぶ項目は見つからなかった。Sonic自身のMixページではSlotごとの出力を設定できる。[ルーティングの公開API](https://steinbergmedia.github.io/vst3_doc/vstinterfaces/classSteinberg_1_1Vst_1_1IComponent.html) · [Sonic Mixページ](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/mixing/mix_page_r.html) · [配線済みMultiの照会ログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-prepared-start.u560edpF/routes-multi.log)

Producerは、追加出力を設定したSonicのSlotを維持する。元の4小節では、Band切替後の最初の音符にピアノが残った。対象パートの鍵盤を離してから8秒空けた対照では、初音からオルガンがHS Out 2で鳴った。任意の追加出力を維持したまま空きSlotへ自動で切り替える経路には、配線を確認する手段が必要になる。[短い間隔と休符の比較](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/sonic-verified.json)

修正版では、8秒の休符を使ったミックスと分割WAVが旧版と全サンプルで一致した。空きSlotを使う別のProjectでも途中再生で発音し、保存前後のVST3コンポーネント状態と準備情報は一致した。Releaseの全CTest 166件が通過した。[空きSlotと分割出力の回帰試験](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-prepared-start.u560edpF/routing-regressions-verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-prepared-start.u560edpF/ctest-final.log) · [Releaseと検証資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-prepared-start.u560edpF/SHA256SUMS)
