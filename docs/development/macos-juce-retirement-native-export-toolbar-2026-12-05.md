# Wave/MIDI ExportツールバーのAppKit操作と浮動窓

2026-12-05。段階6b。Wave/MIDI Exportツールバーの保存先表示、ファイル選択、収録と取消しをAppKitへ移した。Reskiaの本文と区切りをドックと浮動窓で共用し、浮動窓の埋め込みpeerを外した。WAVメニューはAppKitのボタン位置に開き、MIDI開始設定は右ボタンの解放後に開く。警告・設定を閉じた後は元の収録ボタンにフォーカスを戻す。[ツールバー](../../apps/desktop/src/appearance/NativeExportToolbar_mac.mm) · [メニュー・収録との接続](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `94eb81c20a678f181e9dac4cf37763247bba1f86b0d3cb4aa2c40bc08738ff2f` |
| 署名済みZIP | `0a31277fdb85c377dbb2ecfc43af958d4f1b9ac5158152744da60e534ef2b15e` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Path Designer Proof.pro` の英語2×では浮動窓の埋め込みpeerの診断値が `false` で、再ドックも通った。日本語1×はドックからWAV音源一覧を開き、初回描画失敗から復旧した。日英ともAutomaticの確認、Esc、Mix Outputへの変更、収録中の取消しと出力が残らないこと、同じ保存先での再収録を確認した。成功した出力は48 kHz・ステレオ・16 bitで、英語88,576フレーム、日本語88,064フレーム。収録中に発音があり、外部コールバック・モニターの欠落と描画期限超過は0件だった。操作前後でProjectのハッシュは一致した。[英語の浮動収録](../../local/juce-retirement-dec01/appkit-native-export-toolbar-accepted-proof/wav-float-retest-en2/) · [日本語・初回失敗](../../local/juce-retirement-dec01/appkit-native-export-toolbar-accepted-proof/wav-dock-retest-ja1/)

`MIDI Performance Capture.pro` で英語2×の浮動窓と日本語1×のドックから、収録先の確定、開始設定の取消し、リードインの選択、待機と自然終了までの収録を照合した。先行候補と日英のSMFが全バイト一致し、SHA-256は `f536251449f4d22d37e5c3de02763bb88489c82879c3e281fb2a00293a81b641`。別プロセスで浮動窓を `(998, 545)` ptに復元し、開始設定でリードインの選択を確認した。48 kHzで7.500秒、6,144 tickまで演奏し、外部コールバック・モニターの欠落と描画期限超過は0件だった。[浮動MIDI](../../local/juce-retirement-dec01/appkit-native-export-toolbar-accepted-proof/midi-start-final-direct/) · [日本語MIDI](../../local/juce-retirement-dec01/appkit-native-export-toolbar-accepted-proof/midi-start-final-direct-ja1/) · [別起動](../../local/juce-retirement-dec01/appkit-native-export-toolbar-accepted-proof/midi-start-next-final-direct-verified/)

FileOutputの既存出力との衝突を発生させ、警告を閉じて失敗を解除した。既存WAVが一致することを確認し、別名で再試行して有音のステレオWAVを2本、各119,296フレーム得た。外部コールバック・モニターの欠落と描画期限超過は0件だった。音響録音・聴取は統合試験に引き継ぐ。[FileOutputの警告と再試行](../../local/juce-retirement-dec01/appkit-native-export-toolbar-accepted-proof/fileoutput-retry-en2/)

標準ReleaseのCTest全160件と比較構成の全159件が通過した。展開アプリの署名と再リンクした `__TEXT,__text` を照合し、描画専用85オブジェクトのJUCEヘッダー参照は0件だった。標準のリンク入力には `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。候補265件と証拠277件をCT2000X8に保管し、ハッシュと展開アプリの署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-export-toolbar-signed.vyk6qa/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-export-toolbar-2026-12-05.tsv)
