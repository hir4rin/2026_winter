# ゲームのコピー(2026_winter フォルダ)の中で実行。本物では実行しない
use strict;
sub rd{my $f=shift;open my $h,'<:raw',$f or die $f;local $/;my $t=<$h>;$t=~s/\r\n/\n/g;$t} sub wr{my($f,$t)=@_;$t=~s/\n/\r\n/g;open my $h,'>:raw',$f or die;print $h $t}
sub rep{my($f,$a,$b)=@_;my $t=rd($f);my $i=index($t,$a);die "NG $f $a" if $i<0;substr($t,$i,length $a)=$b;wr($f,$t)}
my $t=rd('Sound/SoundManager.cpp');$t=~s/(#include[^\n]*\n)(?!.*#include)/$1#define ChangeVolumeSoundMem(v,h) (DxLib::ChangeVolumeSoundMem(0,h))\n/s;wr('Sound/SoundManager.cpp',$t);
my $s='Scene/SceneMain.cpp';
$t=rd($s); $t=~s/^\xEF\xBB\xBF//; wr($s,"\xEF\xBB\xBF#pragma warning(disable:4996)\n#include <cstdarg>\n#include <cstdio>\n#include <cstdlib>\n#include <map>\n#include <fstream>\n#include <sstream>\n#include <algorithm>\n#include <cmath>\n#include \"Render/ModelShaderManager.h\"\n#include \"Render/EffectManager.h\"\n".$t);
rep($s,"void SceneMain::NormalUpdate()\n{","static void TLog(const char*f,...){FILE*fp=fopen(\"shots/log.txt\",\"a\");va_list a;va_start(a,f);vfprintf(fp,f,a);va_end(a);fclose(fp);}\n#include \"Scene/MovieMock.inl\"\nint g_mmReal=-1;\nvoid SceneMain::NormalUpdate()\n{\n\tif(!g_mm.init){g_mm.init=true;g_mm.Load(getenv(\"MS\"));m_battleManager->SetIsEventPlaying(true);}\n\tm_frameCount++; if(m_frameCount>30)g_mm.real++; float ts=1; g_mm.Update(ts); System::GetInstance().SetTimeScale(ts<0.01f?0.01f:ts);\n\tif(g_mm.real>0)g_mmReal=g_mm.real; if(g_mm.w>=g_mm.end)g_mmReal=-2;\n\t{VECTOR q; float y; g_mm.PosAt(g_mm.ac[\"p\"],g_mm.w,q,y); q=g_mm.W(q.x,q.y,q.z); m_player->SetPos(Vector3(q.x,q.y,q.z));}\n\tm_stage->UpdateGates(getenv(\"MG\")?2:8); m_stage->Update(); {VECTOR l=g_mm.W(0,0,-300); m_stage->UpdateLights(Vector3(l.x,l.y,l.z));}\n\tg_mm.Cam(); m_uiManager->Update(); EffectManager::GetInstance().Update(); return;");
rep($s,"	m_enemyManager->Draw();\n","	g_mm.Draw();\n");
rep($s,"	m_player->Draw();\n","");
rep($s,"const bool hasStartMovie = !m_respawn &&","const bool hasStartMovie = false &&");
rep($s,"if (m_stageType == StageType::Cyber && !m_respawn) StartPlayerStartMovie","if (false) StartPlayerStartMovie");
rep($s,"int startPhase = 0;","int startPhase = getenv(\"MG\")?2:8;");
my $a='Main/Application.cpp';
$t=rd($a); $t=~s/^\xEF\xBB\xBF//; wr($a,"\xEF\xBB\xBF#pragma warning(disable:4996)\n".$t);
rep($a,"	sceneController.ResetScene<TitleScene>();","	Input::GetInstance().Init(); Input::GetInstance().Update(); sceneController.ResetScene<SceneMain>(static_cast<StageType>(getenv(\"MG\")?atoi(getenv(\"MG\")):3)); m_paceMode=PaceMode::None; extern int g_mmReal;");
rep($a,"		//escキーを押すとゲームを強制終了","		if(g_mmReal==-2)break; if(g_mmReal>0){extern bool MMWant(int); if(MMWant(g_mmReal)){char b[128];sprintf_s(b,\"shots/%s_%04d.jpg\",getenv(\"MN\"),g_mmReal);SaveDrawScreenToJPEG(0,0,Game::kRenderWidth,Game::kRenderHeight,b,93);}}\n		//escキーを押すとゲームを強制終了");
rep($a,'#include "Scene/TitleScene.h"',"#include \"Scene/TitleScene.h\"\n#include \"Scene/SceneMain.h\"\n#include \"Main/Input.h\"\n#include <cstdio>\n#include <cstdlib>");
rep($a,"	SetWindowSize(Game::kScreenWidth, Game::kScreenHeight);","	SetDoubleStartValidFlag(TRUE); SetWindowSize(Game::kScreenWidth, Game::kScreenHeight); SetWindowPosition(-1800,100); SetWindowInitPosition(-1800,100);");
$t=rd($s); wr($s,$t."\nbool MMWant(int f){ if(g_mm.only.empty())return true; for(int k:g_mm.only)if(k==f)return true; return false; }\n");
