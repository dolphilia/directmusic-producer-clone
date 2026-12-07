# 初期設定

## VST3とコンテンツを確認する

1. Absolute 7のインストールで使う製品とライブラリを導入します。Steinberg Activation Managerで対象製品を有効にします。Producerが読み込む形式はVST3です。
2. 対象製品を開いて、HALionの音色ブラウザーでGMピアノを検索します。見つからない場合は、Steinberg Library Managerでライブラリの登録とファイルの場所を確認し、音源を開き直して索引の反映を待ちます。
3. Producerを起動し、**アドイン → プラグイン音源…**（Add-Ins → Plug-in Instruments…）を開きます。使う製品のVST3が選べることを確認します。

プラグインを開けることと、特定のProgramを読み込めることを確認しておくと、Mac間で移行するときも同じ手順で点検できます。[Steinbergのコンテンツ登録手順](https://helpcenter.steinberg.de/hc/en-us/articles/14319516236690-Moving-VST-Sound-Content) · [症状別の復旧](troubleshooting.md)

## アプリの標準音源に設定する

1. **表示 → 再生 → MIDI・再生設定…**（View → Transport → MIDI/Performance Options…）を開きます。
2. **Audio Initialization Settings** の **Default Synthesizer** で **HALion 7 (VST3)**、または **HALion Sonic 7 (VST3)** を選び、確定します。
3. 新規Projectで **アドイン → プラグイン音源…** を開き、**Default** 行に対象製品が表示されることを確かめます。Sonicを選んだ場合は先にGM Multiを準備します。[SonicのGM初期設定](sonic.md)

アプリの設定は、Project自身が標準音源を指定していないときに使われます。すでに保存されたProjectに指定があれば、そのProjectの指定が優先されます。既存曲を切り替えるときは、そのProjectを開いて **MIDI・再生設定… → Default Synthesizer** を変更し、試聴してからProjectを保存します。現在読み込まれた音源はプラグイン音源画面の **Default** 行で確認します。[標準音源設定の照合](../../development/halion-default-synthesizer-2026-12-07.md)

## HALionのエディターを開閉する

**表示 → シンセの状態** の近くにある **HALion 7 エディター** または **HALion Sonic 7 エディター** を選びます。エディターが開いている間はチェックが付きます。同じ項目をもう一度選ぶか、エディターの閉じるボタンを押すと閉じます。表示を閉じた後も音源を演奏できます。

**アドイン → プラグイン音源…** の **Default** 行を選び、**Open Editor** からも開けます。この画面はMultiの保存、SonicのGM名の登録、HALion 7の名前付きオートメーションにも使います。[最初の1曲](first-song.md)
