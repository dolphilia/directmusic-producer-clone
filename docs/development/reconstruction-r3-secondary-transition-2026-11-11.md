# R3：SecondaryとTransition（2026-11-11）

Primaryと並行して別のSegmentを演奏できるようにした。Transitionでは、演奏中のPrimaryから次のSegmentへ境界で切り替える。内蔵合成音・DLS・Waveは各Segmentの再生プランに含める。

## 根拠と現在の操作

旧WindowsのConductorはSecondaryの開始時にPerformanceの時計を初期化しない。旧Windowsの並行再生の検証コードは、PrimaryとSecondaryを別の再生IDで停止し、他方が続くことを検査する（L）。境界の種類はMicrosoftのDirectMusic資料も参照した（D）。[旧Conductor](../../legacy/windows/src/producer/conductor.cpp#L870)、[旧並行再生の検証コード](../../legacy/windows/src/producer/main.cpp#L1558)、[DMUS_TIME_RESOLVE_FLAGS](https://learn.microsoft.com/en-nz/previous-versions/ms808252%28v%3Dmsdn.10%29)

- 上段toolbarでSecondary Segmentと開始境界（Now、Next Beat、Next Bar、Segment End）を選び、Play Secondaryを押す。保存済みのStartから始める。Primaryの時計が動いていないときは即時開始し、Secondary自身のTempoを使う。
- 同時に4文書まで重ねられる。同じ文書のSecondaryは1回まで。Stop Secondaryは一覧で選んだSecondaryの予約または演奏に作用する。PrimaryのStopは演奏中のSecondaryを継続し、Primaryの時計が停止すると境界待ちのSecondaryを取り消す。Panicは両方を消音する。
- Primary再生中のTransitionで切替先と境界を選び、Directまたは橋渡し用の既存Segmentを指定する。橋渡しは0 tickから1回演奏する。切替先は保存済みStartから入り、その後は自身のTempo、拍子、loopを使う。Transitionを予約すると切替先がPrimary一覧に選択され、状態欄には実際の演奏元と切替待ちが表示される。
- Beat／Barの前に自然終端を迎えた場合は、終端で開始する。Segment Endは有限loopの最終passを待ち、無限loopでは自然終端が来るまで待つ。Stop／Panicで予約または橋渡しを取り消せる。録音takeとTransitionは同時に開始できない。

Secondaryの境界はPrimaryの拍子・現在位置で解決し、演奏速度には予約時点のPrimary BPMと速度倍率を使う（I）。開始後のPrimaryのTempo変更には追従しない。文書・音源は予約時のスナップショットを使う。Secondaryは独立した合成状態を使い、現在の外部MIDI出力はPrimaryに限る。共有AudioPath／PChannel、保存済み境界フラグ・Grid／Marker、Style／ChordMapを使ったTransitionの自動生成は後続。MicrosoftのComposeTransitionは、編曲を生成する機能として扱う（D）。[IDirectMusicComposer8::ComposeTransition](https://learn.microsoft.com/en-us/previous-versions/ms809001%28v%3Dmsdn.10%29)

## 実装と検証

境界は音声callback内のsample位置で判定する。PrimaryのRendererがブロック内の最初の拍・小節・自然終端を渡す。Secondaryは個別Rendererから固定バッファへ出力し、Primaryの音声に加算する。Transitionは同じRendererで、旧PrimaryのMIDI状態のリセットと切替先の状態復元を境界位置で行う。プランの生成・回収はcallbackの外側で行う。ThreadSanitizerで、プランの採用途中に世代番号が回収可能として公開される競合を検出し、現在と予約の両方を保持してから公開する順序に修正した。

- `transport_secondary`は8 kHzの既知PCMで、120 BPMの4,000 frame目で重なること、3/8拍子、Primary／各Secondaryの独立停止、Panic後の再開始を検査した。callback中の動的確保・解放も検査した。
- `transport_transition`は4/4の16,000 frame目で橋渡しに入り、2,000 frames後に切替先のStartへ移ることを1ブロックで照合した。MIDIのリセットoffset、再生中更新を挟んだ予約の保持、2回反復後の自然終端、次の小節が存在しない短いSegmentも検査した。
- `transport_launch_cancel`は予約中・橋渡し中のStopと、Primary停止とSecondary予約が同じcallbackに届く場合を検査した。macOS Debug／ReleaseのCTest各68件、core ASan／UBSan 67件、core TSanの並行更新と追加のTransport試験4件が成功した。
- Apple M1 Pro、macOS 15.6.1。Release GUIで作業用Projectを開き、Next BarでSecondaryを重ねた。Primary Stop後もWaveのPCMカウンタは130,304から334,080 framesまで進んだ。逆順にSecondaryを止めてもPrimaryの演奏は続いた。小節境界のBridge経由とDirectの両方で切り替え、Panic後はcallback peak 0を確認した。最終Releaseでは、Primary停止中にSegment Endを選んでも即時にSecondaryだけが始まることを再確認した。
- 最終Releaseの10秒負荷試験は48 kHz／256 frames、8 Sequence tracks／64 voices、音符編集4回。1,876 callbacksで処理超過0、最大処理時間0.386 ms、loop 1回だった。今回の計測対象はPrimaryの基準負荷。4つのSecondaryを重ねた長時間負荷は未計測。

合成したProjectの生成コード、`gui-validation.json`、`final-performance-10s.json`、試験ログは`local/evidence/r3-secondary-transition/`に保存した。GUI検証はCore Audio callbackでの出力を確認した。音響録音・聴取、外部MIDI実機、Windowsでの新たな動的比較は検証範囲に含まれない。
