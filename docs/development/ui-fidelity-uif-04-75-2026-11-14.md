# UIF-04-75 Alternate Tempoの上下限と通常値の復元

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-159-zero-tempo-preview.jpg` | Alternate Tempoの数値欄に0を入力した確定前。 |
| `opt-160-zero-tempo-result.jpg` | 確定後は停止画面に戻り、無効状態でx1%を表示。Current TempoとTempo行は100.00。 |
| `opt-162-over-limit-preview.jpg` | 数値欄に10001を入力した確定前。 |
| `opt-163-over-limit-result.jpg` | 確定後は停止画面に戻り、無効状態でx10000%を表示。Current TempoとTempo行は100.00。 |
| `opt-167-tempo-toggle-restored.jpg` | x100%・有効表示に復元。位置線は先頭。 |

原版本文では、0％と10001％を確定したときに警告は出なかった。両端の確定時は補正が無効で、両端を有効にした原版の発音と時間は未観測。[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#tempo-modifier-と試聴速度) · [原版5枚](../../local/evidence/ui-fidelity/UIF-04-75/original.jpg)

変更前のMacでは0と10001の両方で25〜400％の警告が出た。Alternate Tempoでは有限な数値を確定時に1〜10000％へ丸める。倍率の確定と有効・無効は独立し、上下スピンも両端で止まる。再生プランと再生開始位置の計算には検証済みのテンポマップを倍率で変換して使う。譜面上のBPMを検証する既存の上限と、保存済みのテンポ値は従来どおり。[変更前の警告](../../local/evidence/ui-fidelity/UIF-04-75/before-zero-rejected.jpg) · [ダイアログ実装](../../apps/desktop/src/appearance/TransportOptions.cpp) · [再生プラン](../../modules/engine/src/renderer.cpp)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 pt、48 kHz Core Audio callback。前ケースの1/4・100 BPM・6小節のSSBird Studyと、同じDLSを先頭から鳴らす120 BPM・384 tickの短い試験素材を使用した。原版の音源と実音は照合していない。[SSBird Studyの生成元](../../local/evidence/ui-fidelity/UIF-04-73/fixture.cpp) · [短い試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-75/extremes.cpp)

| 条件 | 確認結果 |
| --- | --- |
| 無効中に0％／10001％を確定 | 両幅で入力した数値を確定前に表示。1280 ptはOK、900 ptはEnterで確定し、警告なしで閉じてx1%／x10000%を表示した。無効状態を保持し、上限・下限のスピンは範囲内に留まった。 |
| 100 BPM・6小節の通常速度 | x10000%・無効時と、両幅でx100%・有効へ戻した後の自然終了は3.600秒。停止時の位置線は先頭、画面のOffsetは0。 |
| 100 BPM・6小節で両端を有効 | x10000%は実効10000 BPM、自然終了0.036秒。x1%は実効1 BPM。画面でElapsed 15.083秒、Offset 0.151秒、Current Tempo 100.00、PChannel 11の発音を確認し、停止操作で終了した。 |
| 120 BPM・384 tickで両端を有効 | x1%は実効1.2 BPMで25.000秒、x10000%は実効12000 BPMで0.0025秒（画面表示0.003秒）で自然終了。Core Audio callbackで両端のDLS出力を確認した。x100%では実効120 BPMで0.250秒。 |

倍率の丸めと復元を修正して受入。Macは標準タイトルバーを使い、前ケースから引き続き小数を入力できる。原版5枚と素材10ファイルのSHA-256を照合した。Release CTest 145件とcore ASan／UBSan 144件成功。両端の発音はMacのcallbackとオフラインで確認した。演奏MIDI収録にはSMF固有のテンポ表現範囲があり、今回の試聴比較には含めていない。次はUIF-04-76で通常終了後のx150%の復元を照合する。[Mac比較画像](../../local/evidence/ui-fidelity/UIF-04-75/comparison.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-75/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-75/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-75/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-75/ctest-asan.log)
