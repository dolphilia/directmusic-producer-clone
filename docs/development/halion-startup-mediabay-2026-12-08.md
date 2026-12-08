# MediaBay無応答時のHALion起動

2026-12-08。macOS arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。HALion 7の3系統出力のProjectを起動すると、Producerのウィンドウが表示された後に操作が止まり、Steinbergの `Mediabay Server cannot be reached` が表示された。

## 原因と修正

MediaBayクライアントログでは、12:55:01.600 JSTにローカルのMediaBayへ接続し、12:55:29.616 JSTまで7回タイムアウトした。修正前のReleaseを別の作業コピーで実行して採取したサンプルでは、メインスレッドがJUCEの `VST3PluginInstanceHeadless::initialise` からHALionとSteinbergのMediaClientに入り、応答待ちに留まっていた。JUCEの `createPluginInstanceAsync` は初期化をメッセージスレッドへ予約するため、この待機中はイベントを届けられなかった。[固定JUCEの作成経路](../../third_party/JUCE/modules/juce_audio_processors_headless/format/juce_AudioPluginFormat.cpp) · [SteinbergのVST3スレッド仕様](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/API%2BDocumentation/Index.html)

通常のHALionインスタンスを開く前に、同じVST3初期化を画面なしの別プロセスで最大6秒確認する。Producerは確認中もProjectを表示し、失敗時はHALionを利用できない理由を状態欄と再生要求時に示す。正常終了を確認してから、従来のVST3初期化とMultiの復元を行う。Projectを切り替えたときは、そのProjectの接続確認を取り消す。MIDI/Performance Optionsで同じ音源を選んで再試行すると、保存されたMultiから読み込み直せる。[起動確認](../../apps/desktop/src/playback/HalionStartupCheck_mac.mm) · [Projectの音源復元](../../apps/desktop/src/appearance/PluginInstruments.cpp)

## MediaBay無応答時の照合

変更前は起動から7秒間にメインスレッドの監視タイマーで2回の記録を得た。最終記録は1.15秒時点で、その後7秒まで更新が止まった。修正後は8秒間でHALion 7が33回、Sonic 7が37回更新され、いずれも最大間隔は約0.35秒だった。両方のProjectで起動中のSegment画面を採取できた。エラーはそれぞれプロセス起動から7.48秒と6.72秒に記録され、その後、確認プロセスは残っていなかった。6秒の上限は確認プロセスを開始した時点から計る。

## MediaBayサーバーの無応答

このMacはmacOS 15.8.3（24H241）、Steinberg MediaBay 1.4.10.19。最初に残っていたクライアントログでは、11:41:03.776 JSTに登録済みのサーバー（PID 19452）が応答せず、11:41:30.786までに7回タイムアウトした。クライアントの登録はこの時点で6件、12:55の同じサーバーへの接続時には70件だった。登録は最初のタイムアウト以降にも増えていた。

13:05の調査ではPID 19452が生存し、同じMac上のUnixドメインソケットもそのプロセスが開いていた。プロセスのサンプルではメインスレッドが `CFRunLoopRun` にあり、無応答に至った内部処理は特定できなかった。手元に残ったサーバーログは13:07以降で、無応答が始まった時点のサーバー内部の記録は得られなかった。復旧後の `mediabay3.db` に対する読み取り専用のSQLite `PRAGMA quick_check` は `ok` だった。

今回の症状を解消するMediaBayの更新は確認できていない。Steinbergの公開資料に掲載されたMediaBayは導入済みと同じ1.4.10.19だった。Producer側では起動時の待機を分離して影響を抑える。検証でHALionを反復起動するときは可能な限り通常終了まで確認する。復旧後のサーバーログでは最後のクライアントが切断された後にサーバーが自動終了した。検証中のプロセスの終了方法と最初の無応答との因果関係は未確認。[Steinberg公式の掲載バージョン](https://helpcenter.steinberg.de/hc/en-us/articles/38919570456594-macOS-Golden-Gate-Steinberg-Product-Compatibility)

## このMacでのMediaBay復旧

13:07に応答しなかったサーバーを終了し、サーバーだけを起動した。13:07:52のクライアントログでは、登録済みの旧PID 19452と実行中の新PID 24879の不一致が報告され、接続は回復しなかった。新プロセスが終了した後、13:08:43にHALionの初期化からMediaBayの自動起動に任せると、PID 24942が登録されて接続が復旧した。HALion 7とSonic 7の初期化を確認した。初回の確認プロセスはそれぞれ3.40秒、2.38秒で正常終了した。サーバー登録ファイルと音色データベースは手動編集していない。

通常Releaseを別起動し、両方の保存済みProjectを再生した。Projectを開いて測定を開始してから最初の48 kHz Core Audio callbackの発音まで、HALion 7は3.82秒、Sonic 7は6.10秒だった。別の正常起動の計測では、プラグイン本体の初期化を含むUIタイマーの最大間隔は約1.50秒だった。Releaseの全CTest 161件が通過した。[無応答時と復旧後の測定資料](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-startup-mediabay.BbXdNl) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-startup-mediabay.BbXdNl/ctest-release.log)

同じHALion 7の検証用Project `Test.pro` を修正済みReleaseで開き直した。MediaBayの警告は表示されず、Segment `Three instruments` が開いた。ユーザーも起動直後から操作できることを確認した。

再発時は終了前に発生時刻、`~/Library/Application Support/Steinberg/MediaServer/Logs/` の `Clients` と `Server`、応答しないプロセスのサンプルを記録すると、無応答の発端と復旧操作の結果を照合できる。[ユーザー向け復旧手順](../guides/halion/troubleshooting.md#mediabayが応答しないとき)

18:01のSonic 7の連続起動試験では、MediaBayのクライアントログに `error_DifferentProcessRunning` と接続タイムアウトが残った。約6秒で起動確認が終了し、音源が準備できず、再生要求を受理しなかった。18:04以降の別起動ではMediaBayが自動起動し、両製品でCore Audioの収録が完了した。MediaBayの登録ファイルや音色データベースへの手動操作は行っていない。[タイムアウトした試行](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulation-playback.dNdlxuSX/mediabay) · [再起動後の収録](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulation-playback.dNdlxuSX/continuity/verified.json)
