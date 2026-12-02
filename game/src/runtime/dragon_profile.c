/* 원자 교체·CRC·백업 복구. 시험 세계의 휘장은 이 모듈 입구에서 거부합니다. */
#include "dragon_profile.h"
#include "platform.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>
#include <time.h> /* time.h의 선언을 이용함 */
static uint32_t checksum(const char *p,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=(unsigned char)p[i];for(int b=0;b<8;b++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return ~c;} /* 검사합 관련 처리를 수행함 */
static void hex(const char *src,char *out){static const char digits[]="0123456789abcdef";int n=0;while(*src && n<94){unsigned char c=(unsigned char)*src++;out[n++]=digits[c>>4];out[n++]=digits[c&15];}if(!n)out[n++]='-';out[n]=0;} /* hex 함수의 처리 범위를 정의함 */
static int digit(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;} /* digit: c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1 반환 */
static int unhex(const char *s,char out[48]){if(!strcmp(s,"-")){out[0]=0;return 1;}size_t n=strlen(s);if(n>94 || n%2)return 0;for(size_t i=0;i<n;i+=2){int a=digit(s[i]),b=digit(s[i+1]);if(a<0||b<0)return 0;out[i/2]=(char)((a<<4)|b);if(!out[i/2])return 0;}out[n/2]=0;return 1;} /* unhex 함수의 처리 범위를 정의함 */
static int payload(const GameDragonProfile *p,char *out,size_t size){char h[3][97];for(int i=0;i<3;i++)hex(p->castle[i],h[i]);return snprintf(out,size,"{\"version\":1,\"mask\":%u,\"castle_hex\":[\"%s\",\"%s\",\"%s\"],\"earned_utc\":[%d,%d,%d],\"first_day\":[%d,%d,%d]",p->mask,h[0],h[1],h[2],p->earned_utc[0],p->earned_utc[1],p->earned_utc[2],p->first_day[0],p->first_day[1],p->first_day[2]);} /* payload 함수의 처리 범위를 정의함 */
static int read_profile(GameDragonProfile *p,const char *path){int size=0;unsigned char *bytes=game_read_bytes(path,&size);if(!bytes || size<1 || size>1024){free(bytes);return 0;}char text[1025];memcpy(text,bytes,(size_t)size);text[size]=0;free(bytes); /* 기준점 처리를 읽음 */
    GameDragonProfile v={0};char h[3][97];unsigned crc=0;int body=0,end=0;
    int count=sscanf(text,"{\"version\":1,\"mask\":%u,\"castle_hex\":[\"%96[0-9a-f-]\",\"%96[0-9a-f-]\",\"%96[0-9a-f-]\"],\"earned_utc\":[%d,%d,%d],\"first_day\":[%d,%d,%d]%n,\"crc32\":%u}\n%n",&v.mask,h[0],h[1],h[2],&v.earned_utc[0],&v.earned_utc[1],&v.earned_utc[2],&v.first_day[0],&v.first_day[1],&v.first_day[2],&body,&crc,&end);
    if(count!=11 || !end || end!=size || v.mask>7 || crc!=checksum(text,(size_t)body))return 0; /* count!=11 || !end || end!=size || v.mask>7 || crc!=checksum(text,(size_t)body) 조건에 따라 분기함 */
    for(int i=0;i<3;i++)if(!unhex(h[i],v.castle[i]) || v.earned_utc[i]<0 || v.first_day[i]<0)return 0;
    *p=v;return 1; /* p: v;return 1 저장 */
}
int game_dragon_profile_load(GameDragonProfile *p,const char *dir){char path[GAME_PATH_BYTES],backup[GAME_PATH_BYTES];memset(p,0,sizeof(*p));if(!game_join_path(path,sizeof(path),dir,"dragon_medals.json") || !game_join_path(backup,sizeof(backup),dir,"dragon_medals.json.bak"))return 0;if(read_profile(p,path))return 1;return read_profile(p,backup);} /* 드래곤 기준점 처리를 불러옴 */
int game_dragon_profile_save(const GameDragonProfile *p,const char *dir){char path[GAME_PATH_BYTES],backup[GAME_PATH_BYTES],temp[GAME_PATH_BYTES],text[1024];if(p->mask>7 || !game_make_dirs(dir) || !game_join_path(path,sizeof(path),dir,"dragon_medals.json") || !game_join_path(backup,sizeof(backup),dir,"dragon_medals.json.bak") || !game_join_path(temp,sizeof(temp),dir,"dragon_medals.json.tmp"))return 0;int n=payload(p,text,sizeof(text));if(n<0 || n>900)return 0;uint32_t crc=checksum(text,(size_t)n);int tail=snprintf(text+n,sizeof(text)-(size_t)n,",\"crc32\":%u}\n",crc);if(tail<0 || !game_write_bytes(temp,text,(size_t)(n+tail)))return 0;GameDragonProfile checked;if(!read_profile(&checked,temp))return 0;if(read_profile(&checked,path) && platform_copy_file(path,backup))return 0;return platform_replace_file(temp,path)==0;} /* 드래곤 기준점 처리를 저장함 */
int game_dragon_profile_award(GameDragonProfile *p,int difficulty,const char *castle,int day,int eligible){if(!eligible || difficulty<0 || difficulty>2 || !castle || strlen(castle)>=48 || (p->mask&(1u<<difficulty)))return 0;p->mask|=1u<<difficulty;snprintf(p->castle[difficulty],48,"%s",castle);p->first_day[difficulty]=day;p->earned_utc[difficulty]=(int32_t)time(NULL);return 1;} /* 드래곤 기준점 award 관련 처리를 수행함 */
