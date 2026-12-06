# Patternの音符とカーブのVariationsをAppKitに直接配置

内蔵Patternの音符のVariations/FlagsとカーブのVariationsを浮動AppKit窓に直接載せた。音符の説明と32のチェック欄は既存の選択編集、保存と履歴を使う。Note(s)、Curve(s)、Resetとの間は共用タブで切り替える。[AppKit本文](../../apps/desktop/src/editors/NativePatternVariationProperties_mac.mm) · [編集と保存](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名・展開したarm64実行ファイルのSHA-256は `2badafef778f29dd29e963f4297f5b575e8dfcde9fb6d4ff072b4d099a1845dd`、ZIPは `ddacf7b95862a93d4c0fbb0f092c4d8452fc716588abde9fa2ec8eff2d7b1251`。標準160件と比較159件のCTestが通過した。CT2000X8上で候補265ファイルと操作資料582ファイルのハッシュ、展開アプリの署名を照合した。標準の描画専用124オブジェクトのJUCEヘッダー依存は0件。製品全体には `juce_graphics` が18入力、`juce_gui_basics` が5入力残る。[保管台帳](../../local/external-storage/juce-retirement-native-pattern-variations-2026-12-05.tsv) · [リンク監査](../../local/juce-retirement-dec01/appkit-native-pattern-variations-signed.XfuwZD/linkage/)

- `CC Study.pro` の `Single.sgp` で音符のVariation 32とカーブのVariation 31を順にオンにし、各編集のUndo／Redo、他のタブと別起動を確認した。英語2×で、音符本文196,416画素、カーブ本文166,656画素、各タブ27,000画素と、2画面のAX値・矩形が先行 `5ce51408…` と一致した。日本語1×で初回の描画失敗から復旧し、英語の2×→1×→2×で前フレーム保持、復旧、診断PNGを確認した。[画像と日英の操作](../../local/juce-retirement-dec01/appkit-native-pattern-variations-proof.nh6eRX/) · [画素比較](../../local/juce-retirement-dec01/appkit-native-pattern-variations-proof.nh6eRX/accepted-pixels.txt)
- 音符だけを変更したSGPは `bb68118e7d9705cfb6d6ed97df27a04c9df4b08680f6ab8c7a2048fbfa42cbcc`、両方変更後は `670099777341f23520d771aeabb97bc5871b4a77e2997e079f29bdaf2c5f30bb` で日英・倍率変更と先行が一致した。独立RIFF検査では `note` のマスク `0000000f`→`8000000f`、`crve` の `0000000a`→`4000000a` を確認した。カーブ選択前に表示側でVariation 2をオンにした操作は `pprc` の1→3として保存される。カーブのUndoはこの表示状態と音符の変更を保ち、カーブのマスクを戻した。[独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-pattern-variations-proof.nh6eRX/accepted-riff.txt)
- `CC Study.pro` から参照DLSを解決し、0〜6,144 tickの範囲WAVを比較した。48 kHzの230,400フレームが先行と全バイト一致し、SHA-256は `6efb8788cba1ac4514fc429c44f0979bbad1e656c797ed0cf5a5b4b0f2bf88dc`。別プロセスの48 kHz Core Audioで初回DLS 6,080フレーム、再演奏と2回のStop後のピーク0を確認した。SGP単体で開いた試行では参照DLSを解決できなかったため、Projectを開き直して照合した。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-pattern-variations-proof.nh6eRX/audio/)

音響録音・聴取と物理ディスプレイ間の移動は統合試験へ引き継ぐ。
