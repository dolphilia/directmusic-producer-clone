# UIF-06-62 Style TrackのSeed 1とMIDI収録

## 原版と比較用入力

O。Style TrackのSeed資料の図13〜16を個別に目視した。図13はSeed 1を確定して開き直した状態で、値1全体が選択されている。図14ではWave/MIDI Export Toolbarの右欄で `23-off-first.mid` を指定し、収録待機にしている。図15・16はPlay From Startから約3.59秒／3.61秒、第4小節の途中で、停止ボタンと収録名、赤い再生カーソルが見える。本文のEnableオフ3回はすべて異なる音高列、Seed 1の2回は同一列。本文と4図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。原版の生SMF・凍結SGPは手元の資料に含まれていない。[原版の記録](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md#手入力と自動生成) · [図13](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-13-seed-one.jpg) · [図14](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-14-midi-export.jpg) · [図15](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-15-playing-off.jpg) · [図16](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-16-playing-one.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-62/reference.sha256)

D。UIF-06-61の合成Project2を幅ごとに複製した。Segment2は8小節、4/4、240 BPM、Repeat 0。外部Style1には1小節のPattern1、PChannel 1のPart、in random order、Lock ID Noneがあり、4つのVariationごとにC 4〜C 7のいずれかが第1・第3拍にある。比較用入力の各音は192 tick、Velocity 96。原版の説明にある拍頭の位置と音高を使用した。[入力の来歴](ui-fidelity-uif-06-59-2026-11-15.md#原版と比較用入力) · [Seed 0の保存版](ui-fidelity-uif-06-61-2026-11-15.md#保存別起動と判定)

## 試聴のSeedと選択順

L・D。修正前の1280 ptではEnableオフの2本のSMFが全バイト一致し、Seed 1の列は `60, 84, 48, 48, 84, 60, 84, 60` だった。試聴の開始ごとに既存の再生開始用Seedを利用し、EnableオフまたはSeed 0のStyle Trackへ渡すようにした。非ゼロの固定Seedは試聴開始時の値に影響されない。DirectX SDKはSeed 0の指定でシステム時計を用いる既定動作に戻ると記載している。[修正前の収録](../../local/evidence/ui-fidelity/UIF-06-62/verification.json) · [試聴のSeed設定](../../apps/desktop/src/playback/SegmentPlayback.cpp#L640) · [DirectX SDKのGUID_SeedVariations](https://documentation.help/DirectMusic/guidseedvariations.htm)

I・D。原版資料の固定Seed 1、777、351406504の各8値は、`std::minstd_rand` と同じ漸化式で4回進めるごとに第2値を候補数で割った余りを使うと一致した。原版形式のSeedを持ち、1 Pattern・1ランダムVariationグループのStyleで、PatternとVariationの選択に各1回、その後に選択された音符ごとに1回進める規則を採用した。音符分は再生プランの作成時に剰余乗算の係数を求め、演奏中は係数を1度掛ける。この規則は記録からの推定。複数Patternや複数グループの原版での呼出し順は未照合。[独立した8値×3の照合](../../local/evidence/ui-fidelity/UIF-06-62/verification.json) · [レンダラーの選択処理](../../modules/engine/src/renderer.cpp#L2658)

## 収録、保存と判定

L。1280／900 ptでStylesヘッダーのPropertiesを開き、Enableを切り替えた。Enableオフを保存して3回試聴し、オンに戻してSeed 1を確定。開き直した編集欄で1全体の選択を確認した。両幅ともViewから書き出しツールバーを表示し、MIDI欄の保存名を指定、収録待機のボタンからPlay From Startで再生。オン・オフの第4小節で再生カーソル、停止ボタン、MIDI収録名、Elapsed・Offsetを撮影した。自然終了後は収録名欄が空になり、Play From Startと8.000秒の完了表示が戻った。最後に収録用の行を隠した。再生中のMac版は収録行にDiscard MIDI Takeボタンを表示する。[Seed 1の再表示](../../local/evidence/ui-fidelity/UIF-06-62/wide-seed-one.txt) · [収録待機](../../local/evidence/ui-fidelity/UIF-06-62/wide-off-1-armed.jpg) · [900 ptのオフ再生](../../local/evidence/ui-fidelity/UIF-06-62/narrow-off-2-midplay.jpg) · [1280 ptのSeed 1再生](../../local/evidence/ui-fidelity/UIF-06-62/wide-on-1-midplay.jpg) · [自然終了後](../../local/evidence/ui-fidelity/UIF-06-62/narrow-complete.jpg)

L。各幅のEnableオフ3本はすべて異なり、Seed 1の計4本は全バイト一致。第1〜8小節の音高は `72, 84, 84, 60, 72, 60, 48, 84` で、原版の本文と一致した。Macの13本を読み、PPQN 768、テンポ250,000 µs／拍、PChannel 1、第1・第3拍のNote On 16件、各192 tickでのNote Offを確認した。48 kHzの監視では8.000秒・24,576 tickで自然終了し、収録欠落は0。オフの保存SGPでは `psrd` のEnableが0、最終保存は1／1。最終SGPの差はSeedの1バイト、PROの差はSegment2参照の更新時刻のみで、Style1.stpと他の2文書は複製元と全バイト一致した。Release CTestは145件成功し、`style_track`にSeed 1の音高列と試聴開始ごとの切替を照合する回帰を加えた。[記録とバイト比較](../../local/evidence/ui-fidelity/UIF-06-62/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-62/ctest-release.log)

図13〜16を目視（累計16／36）。Seed 1の確定・再表示、Enableオフの試聴ごとの変化、Seed 1の原版記録との音高一致、MIDIの拍位置・自然終了・保存を修正して受入。原版の生SMF比較、未観測のPattern構成の乱数順、再起動後のSeedの反映、実音・物理MIDIは保留。次は図17〜19でSeed 777の試聴と、12345の入力を取り消した後の保存値を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
