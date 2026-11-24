# UIF-06-43 順番再生とReset切替後の第4小節

## 原版の図と入力

O。図07と08を個別に目視した。07はResetオフの2回目、08は同じセッションでオンにした後。両方でPChannel 13の2が赤く、赤い位置線は第4小節にある。07のElapsedは2.032秒、08は2.050秒。原版本文ではオフの初回を含めた3回とも2だった。この6小節の3試行に対応するMIDIは本文に個別の収録リンクがなく、原版のResetオフ／オンの保存SGPも手元と調査2コミットで未取得。本文と2図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#variation-ボタンと再生順の設定) · [図07](../../legacy/windows/docs/analysis/original-gui/figures/varplay-07-reset-off-replay.jpg) · [図08](../../legacy/windows/docs/analysis/original-gui/figures/varplay-08-reset-on-replay.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-43/reference.sha256)

D。UIF-06-42の6小節・1/4・100 BPMの保存版を両幅用に複製した。PChannel 13の表示マスクは3、Playは `in order from first`。Resetオフ版の同一プロセスでオフ2回とオン1回を実行し、オン保存版は別プロセスの初回に使用した。UIF-06-39で収録した単独1と単独2のSMFを対照にした。[オフ／オン版の来歴](ui-fidelity-uif-06-42-2026-11-15.md) · [単独表示の来歴](ui-fidelity-uif-06-39-2026-11-15.md#macos-release版での照合)

## macOS Release版での照合

L。1280／900 ptでWave/MIDI Export Toolbarから各保存先を指定して待機させ、毎回Play From Startから自然終了まで収録した。第4小節の先頭1.800秒を挟む第3小節後半と第4小節で、赤い番号、位置線、収録中のファイル名を採取した。両幅ともオフの初回、オフの2回目、オンへ切替直後、オン保存版の別起動初回は、すべて13の1が赤かった。全試行の自然終了で3.600秒、Offset 0、赤い番号とMIDI出力名の消失を確認した。[1280 ptのオフ2回目](../../local/evidence/ui-fidelity/UIF-06-43/wide-off-repeat-after-pt.jpg) · [1280 ptのオン切替後](../../local/evidence/ui-fidelity/UIF-06-43/wide-on-after-toggle-after-pt.jpg) · [900 ptのオン保存版の初回](../../local/evidence/ui-fidelity/UIF-06-43/narrow-on-cold-after-pt.jpg) · [自然終了](../../local/evidence/ui-fidelity/UIF-06-43/narrow-on-cold-ended.txt)

L・D。両幅4条件の計8本を独立に解析した。8本すべて単独1のSMFと全バイト一致。チャンネル13はNote On 8件で、3,456 tick・キー84を含む。CC1は第3小節の1,599〜2,176 tickに82件、第4小節の2,438〜2,975 tickに93件あり、下降は114→19。1280 ptで別途、Resetをオフに戻して1を外し、2を単独試聴した。赤い2が出て、Note On 6件、両区間に追加のCC1なし。単独2の対照SMFと全バイト一致した。その直後に1を1回クリックして両表示へ戻すと、再び赤い1と単独1のSMFになった。[オフ初回のSMF](../../local/evidence/ui-fidelity/UIF-06-43/wide-off-first.mid) · [オン切替後のSMF](../../local/evidence/ui-fidelity/UIF-06-43/wide-on-after-toggle.mid) · [2の単独試聴](../../local/evidence/ui-fidelity/UIF-06-43/wide-diagnostic-solo2-after-pt.jpg) · [2のSMF](../../local/evidence/ui-fidelity/UIF-06-43/wide-diagnostic-solo2.mid) · [両表示へ戻したSMF](../../local/evidence/ui-fidelity/UIF-06-43/wide-diagnostic-after-solo2.mid) · [イベント列と画像の照合](../../local/evidence/ui-fidelity/UIF-06-43/verification.json)

D・I。macOSは開始操作ごとに `updateAudio` を呼び、内蔵Patternの準備中に固定seedで `StyleVariationState` を作る。準備中のPattern反復には同じ状態を使う。内蔵Patternは `stylePhrase` のMotifに限定されたReset処理には入らず、単独指定時も次の準備へ選択を返す経路がない。原版の同じ資料では後の条件で、2を単独試聴してから両表示に戻すと冒頭のMIDIが2になったと記録されている。同梱Helpは、Resetオフでは選択サイクルを引き継ぎ、オンではサイクル先頭から始めると説明している。この6小節試行の原版が初回から2を使う条件は確定していない。次の調査では、原版が別資料に記録した単独試聴前後・実際のループ折返しを対照にする。[再生の入口](../../apps/desktop/src/Main.cpp#L1513) · [内蔵Pattern準備](../../apps/desktop/src/playback/SegmentPlayback.cpp#L500) · [選択とResetの処理](../../apps/desktop/src/playback/StylePlayback.cpp#L170) · [原版の先行試聴](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#コード変更の有無と再生結果) · [同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/patterntrackproperties.htm#L76)

L・D。4プロセスは終了コード0。各プロセスの最終モニターは自然終了4,608 tick、48 kHzのCore Audio callback、DLS発音フレームと収録ドロップ0を示した。試験中の編集を保存せず閉じ、4コピーの各22ファイルを入力と照合。Release CTest 145件成功。実音録音・聴取と物理MIDIはこのケースでは未実施。[照合結果](../../local/evidence/ui-fidelity/UIF-06-43/verification.json) · [1280 ptの連続再生モニター](../../local/evidence/ui-fidelity/UIF-06-43/wide-sequence-monitor.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-43/ctest-release.log)

## 判定

第4小節前後の番号・位置線・自然終了と収録の照合を完了し、**順番再生とResetの原版互換は保留**。13の開始選択は原版記録が2、Macの両表示試行が1。単独試聴からの引継ぎも両環境の観測に差がある。製品コード変更を伴わない調査結果として記録し、UIF-06-45で先行試聴とResetを区別する比較を行う。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
