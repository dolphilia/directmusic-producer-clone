# UIF-04-86 Waveテンポ試験後のProject閉鎖と標準Viewへの復元

O。原版の `wavetempo-28-final-view.jpg` は1280×752 px。Projectを閉じたメインウィンドウで、左のProject Treeと灰色の作業領域は空。ViewのチェックはProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目。Wave/MIDI Export Toolbarを含む他の表示項目にはチェックがない。試験記録では終了時のAlternate Tempoはx100%有効、試聴速度は120 BPM相当。試験コピーの28ファイル中、Projectファイルのハッシュだけが変わった。[原版画像](../../legacy/windows/docs/analysis/original-gui/figures/wavetempo-28-final-view.jpg) · [原版の終了記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-context.md#録音画面の時刻保存値の照合)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Release。通常幅1280×828 ptの試験専用設定を、x150%無効、Wave/MIDI Export Toolbar表示で開始した。BGDawnを90 BPMで自然終了させた後、第三小節のWaveを選んだSegment1を先頭から試聴した。Core Audio callbackは実効90 BPM・281,001 Waveフレームを記録し、画面はWave 00:04.250、自然終了8.000秒、Offset 0だった。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-86/fixture.cpp) · [試聴の自然終了](../../local/evidence/ui-fidelity/UIF-04-86/main-wave-ended.jpg)

停止中に倍率ボタンを右クリックし、Alternate Tempoの150を100に入力し直してReturnで確定した。x100%無効の表示を確認してから、左クリックで有効にした。FileのClose Projectで子窓とTreeの項目が消え、PrimaryとCurrent Tempoは空欄になった。ViewからWave/MIDI Export Toolbarを隠すと、作業領域上端は114 ptから84 ptに戻った。1280 ptと900 ptで、Viewの標準4項目だけにチェックが付くことを確認した。[倍率を戻した画面](../../local/evidence/ui-fidelity/UIF-04-86/main-enabled.jpg) · [閉鎖後の画面](../../local/evidence/ui-fidelity/UIF-04-86/main-closed-standard.jpg) · [1280 ptのView](../../local/evidence/ui-fidelity/UIF-04-86/main-final-view.jpg) · [900 ptのView](../../local/evidence/ui-fidelity/UIF-04-86/narrow-final-view.jpg)

通常終了後、同じ設定を別プロセスで読み込んだ。Project Treeと作業領域は空、Current Tempoは灰色の120、倍率はx100%有効。両幅で標準4項目を確認した。900 ptで同じProjectを手動で開き、最初のSegment1を再生すると、実効120 BPMで210,750 Waveフレームを出力し、6.000秒で自然終了した。その後Projectを閉じて通常終了した。試験素材6ファイルのSHA-256は一致。設定では閉じたProjectのパスが消え、倍率1.0・有効と書き出しツールバー非表示を保持した。[別起動直後](../../local/evidence/ui-fidelity/UIF-04-86/restart-empty.jpg) · [別起動の900 ptのView](../../local/evidence/ui-fidelity/UIF-04-86/restart-narrow-view.jpg) · [再読込後の自然終了](../../local/evidence/ui-fidelity/UIF-04-86/restart-wave-ended.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-86/ax.json) · [設定とcallbackの照合](../../local/evidence/ui-fidelity/UIF-04-86/verification.json)

閉鎖、標準View、倍率の復元を現行実装で受入。MacのViewはPropertiesの下にZoom In、Zoom Out、Transportがあり、空の作業領域でもStatus BarにNo primaryと時刻の0を表示する。試験の発音はCore Audio callbackで確認し、演奏WAVの収録と音響録音・聴取は未実施。Release CTest 145件成功。テンポ文脈の調査文書は台帳の47枚すべてを目視済みとした。[資料台帳](../plans/macos-original-gui-source-register.md) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-86/ctest-release.log)
