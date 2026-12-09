# 場面に合わせて聴かせる4曲

2026-12-09。ユーザー提供の4曲をUnreal本編へ導入。旧Siv3DのMusicPlayerは現行Unrealでは呼ばれていなかったため、独立した `FGunyuMusic` を追加した。

## 割り当て

| 場面 | 曲 |
| --- | --- |
| 出会い・勝利後 | 絢爛華麗 |
| 軍議・敗戦後 | Shenxian |
| 初陣（任務0）・通常戦闘 | Wuxia3 |
| 初陣以外の大決戦 | 霊華ノ封刃 |

`ReadMusicScene` は実際の公開Presentationを読み、敗戦を勝利曲にしない。戦闘中の短い台詞で毎回別の曲へ変えず、会話画面・記録画面・行軍以外の戦法演出で音量を42%へ下げ、終わると戻す。2.5秒の曲間フェードと曲末／曲頭の重なりを使い、最大2声に制限する。拍を合わせたリミックスではない。

演奏速度は1倍固定。ゲームの1〜5倍速と分離し、毎フレームや同一場面の台詞送りで冒頭へ戻さない。フォーカス喪失中とOP中は本編BGMを一時停止し、再開時は位置を保持する。OPには独自のミュート操作があり、本編BGM設定とは別。

F6の記録画面でON/OFF・20/40/60/80/100%を変更できる。初期値60%。設定はGameUserSettings.iniへ保存し、物語セーブ形式32は変えない。記録画面には現在の曲・作者を表示し、長い内容はスクロール可能。

## 音源とGitからの復元

- `Unreal/ArtSource/SelectedMusic`：受領MP3のコピーと調整済みWAV。原本は変更しない。
- `Unreal/Content/Audio/SelectedMusic`：Editorで編集できる4つのSoundWave。Bink形式でゲームへCookする。
- 上の二つのディレクトリはローカルに保存し、公開Gitから除外。特に「絢爛華麗」の規約では音源データの二次配布は禁止、チーム内共有は可。公開リポジトリを音源の配布場所にしない。
- `Unreal/ArtSource/selected-music.json`：原本SHA-256、測定音量、適用ゲイン、長さ。これはGitへ保存。
- 新しいチェックアウトでは、作者から取得した同じ4ファイルを用意して次を実行する。

```powershell
python Unreal/Tools/prepare_selected_music.py --source-dir '音源フォルダ' --ffmpeg 'FFmpeg実行ファイル'
# Unreal Editorを閉じて実行
$project = (Resolve-Path Unreal/GunyuTactics.uproject).Path
$import = (Resolve-Path Unreal/Tools/import_selected_music.py).Path
& 'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' $project -run=pythonscript "-script=$import" -unattended -AllowCommandletAudio
```

単体版へはCook済みのゲームアセットをPakに同梱し、生のMP3／WAVをコピーしない。`package.ps1` は4曲が欠けていたら明示的に停止し、無音の版を誤って配布しない。[曲・作者・出典・編集内容](MUSIC_CREDITS.md) も配布フォルダへ同梱する。

## 確認と限界

`Unreal/Tools/test_music.ps1` は実音声デバイスで4曲と各曲末の繰返し、場面選択、2声以下のクロスフェード、ミュート、演出中の音量低下、背景とOPの一時停止／位置保持、視聴前後のキャンペーン一致を検証する。`-Packaged` は単体版。別のUserDirを使い、個人の進行や音量設定を変更しない。

音源は一定のゲイン調整のみでダイナミクスを保つ。波形・音量測定と実再生の検証は、全曲を人が聴いて継ぎ目や場面への適合を評価したこととは区別する。次は実際のプレイで、戦闘中の効果音との音量差、敗戦後の静けさ、各曲の戻り方を詰める。

今回の確認結果：Editor／Development単体版のビルドとMusic QA、単体版の既存OP QAが成功。両版のF6画面を目視し、音量操作・曲名・作者表示を確認。4曲の調整後音量は実測でいずれも-18.00 LUFS、true peakは-9.49〜-6.98 dBTP。
