# R4：PCM編集・Region管理（2026-11-11）

追記：以下はPCM編集・Region管理を接続した時点の記録。その後のWave文書・配置・書出しは[後続記録](reconstruction-r4-wave-2026-11-11.md)を参照。以下の件数・hash・未完了項目は当時の範囲として保持する。

状態：DLS内PCMのtrim／scale、Regionの追加・複製・削除を接続した。各操作が保存・再読込・Undo／Redo・PCM再生へ届く。**R4と計画全体は継続中**。Wave文書／Segment配置／音声書出し、残るPCM操作、Band key range／transpose、MIDI monitorのDLS追従等は未完了。

前段は[DLS基本編集の記録](reconstruction-r4-dls-2026-11-11.md)、正本は[先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)。legacy原本は変更していない。

## 参照と編集規則

[旧DLS codec](../../legacy/windows/src/producer/dls.cpp)の整数PCM scale・Region複製／削除と、[旧Wave PCM編集](../../legacy/windows/src/producer/wave_pcm.cpp)の位置metadata更新をLとして参照した。Windows UI・COM・旧ライブラリには依存しない。Macのボタン配置、波形drag、trimの半開範囲と以下の交差・clamp規則はIであり、原版の新しい動的確認を行った意味ではない。

- `wave_edit.h`は8／16-bit integer PCMを対象にする。interleaved channel数、sample rate、bit depth、fmt拡張を変えず、各チャンネルを直接編集する。DLS再生側のmono投影は別の制限として残る。
- Scaleは0〜400%で、各整数sampleを`sample * percent / 100`で0方向へ切り捨て、8-bitは−128〜127、16-bitは−32,768〜32,767へclipする。8-bitの保存値は128を加えたunsigned。Region attenuationやWSMPの音量を変更する操作ではない。
- Trimはsample frameの`[begin,end)`のみ保持し、空範囲を拒否する。loopは選択範囲との交差を取り、開始を`begin`だけ移す。交差が空ならloopを除去する。WSMPのlengthとSMPLのinclusive endを区別する。
- cueのposition／sample offsetを残る範囲の両端へclampし、identityとlabelを維持する。`adtl/ltxt`の長さも交差へ更新する。`fact`のframe数、WSMP／SMPLのloop数も更新する。header・record拡張、tail、未知chunk・paddingを保持する。
- playlist順序の`plst`、Broadcast Wave time referenceの`bext`を持つtrimは未対応として拒否する。`PEAK`／`levl`を持つPCM編集も派生peakを再構築できないため拒否する。すべてのWave metadataに対応したとの意味ではない。

既知の位置metadataが不正なら、PCMだけを先に変更して保存しない。trimはコピー上で検査後に採用し、Document commandが文書・dirty・履歴の境界になる。

## DLSの共有参照とRegion

`trimDlsWave`はWave pool内のPCM・Wave WSMPに加え、**同じWaveを参照する全Instrumentの明示Region WSMP**を同じframe座標で更新する。Wave継承中のRegionにはoverrideを製造しない。cue index／alias cueを維持し、pool内の未知chunkも数えて`ptbl` offsetを再計算する。隣のWave、collection／Wave identityを変更しない。

Region追加は選択Waveを使う全音域・全velocityのRegionを作り、Waveのsample設定を継承する。複製は元の`rgn `／`rgn2`、articulation、未知chunk・paddingをコピーする。削除は選択Regionだけを取り除き、`insh`の数を更新する。最後のRegionの削除も可能で、空Instrumentは再びAdd Regionで編集できる。

## Mac画面

DLS窓のPCM / Trimページで波形をdragし、またはKeep from／Keep toへframeを入力する。Trim to Rangeで切り出し、PCM volume (%)とScale PCMで音量変更する。Enterはframe欄ならtrim、volume欄ならscale、Escapeは未確定値を戻す。いずれもWave全体の操作で、同じWaveを使うRegionへ反映される。

RegionページにはAdd Region／Duplicate Region／Delete Regionを追加した。共通のDocument commandを使用し、1回のUndoでPCMと全参照loop、または1回のRegion操作をまとめて戻す。再生プラン更新は既存の非RT構築／不変PCM経路を使う。

## 検査と保存物

Debug／ReleaseのCTestは各**50件成功**、JUCEなしASan＋UBSanは**49件成功**。音声のオフライン13件も含む。今回はrenderer／thread同期を変更しておらず、前段のTSan記録を新しいTSan実行結果へ読み替えない。

| 追加ケース | 検査内容 |
| --- | --- |
| wave_pcm_scale | stereo各チャンネルの値、8／16-bitのsigned／unsigned、clip・silence、fmt／identity／未知padding保持、非対応形式の拒否 |
| wave_pcm_trim | frame境界、WSMP拡張loop、SMPL inclusive end・sampler data、cue／labelled range・fact、Undo／Redo・再読込 |
| wave_position_validation | truncated／duplicate／非連続cue、不正label・loop・未対応metadata・範囲を拒否し、文書・dirty・履歴を保つ |
| dls_regions | rgn2を含む複製、最後のRegion削除・再追加、数と所有関係、articulation・未知data・pool保持、履歴 |
| dls_pcm_edit | 複数Instrumentとalias cue、継承／明示／交差しないloop、隣のPCM・opaque pool保持、offset補正、一括Undo・no-op scale |

実画面では前段の自作Projectを`local/evidence/r4-dls-pcm/gui/`へコピーし、旧milestoneの保存物を上書きせずに実施した。

1. 波形dragで610〜3,811 framesの選択値を確認。その後240〜3,840を入力し、4,800→3,600 framesへtrim。1回のUndoで4,800、Redoで3,600へ戻ることを確認。
2. PCMを50%へscale。既存Regionを複製して音域36〜47へ変更。新しいRegionを追加し、削除→UndoでRegion 3を選べること→Redoを確認してProject保存。
3. Region 1のSample / Loopページで、loop start 0／length 3,480への補正を確認。元は120〜3,720であり、trim 240〜3,840との交差に一致する。
4. production codecを使わないPython `struct`解析で、保存PCMの全3,600 sampleが元PCMの`[240:3840]`を50%へ整数scaleした値と一致することを確認。2 Regions、音域、EG1複製、Wave loop 3,600／Region loop 3,480、pool cue、Band GUID参照、元のcollection／Wave identityの保持も確認。

解析手順は`audit.py`、結果と原入力／保存物hashは`independent-dls-pcm-audit.json`に記録した。Releaseの別プロセスでProjectからBand経由のPCM再生と、DLS単独の独立試聴を行った。`sampled-audio-release-final.json`／`audition-audio-release.json`はPCM read framesの増加、途中Stop／再演奏、両Stop後peak 0、errorなしで成功した。再読込画像も確認した。

これは実Core Audio callbackへ渡したPCMと停止の検査である。音響録音・system loopback・原版との音色比較、全DLS適合、R7の最終負荷を合格にした意味ではない。検査logと範囲は`local/evidence/r4-dls-pcm/current-validation.json`へ保存する。

## 次の作業

R4-03のWave文書／波形編集窓・loop・Segment配置・指定範囲の音声書出しへ進む。通常のWAVをProject文書へ取り込む際の新identity、音楽位置とsample位置、stereo出力の扱いも明確にする。Band key range／transpose、MIDI monitorのDLS追従、R2の残るUI回帰、R3 secondary／Transition、R0実音、R5〜R7は引き続き計画内に残す。
