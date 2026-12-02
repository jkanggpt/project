"""기존 픽셀 원화의 조명 비교 화면을 대화용으로 묶습니다."""
import argparse
import base64 # import base64 모듈을 이용함
import json
from pathlib import Path

def main(): # main 함수의 입력과 처리 범위를 정의함
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('scene',type=Path)
    parser.add_argument('output',type=Path) # parser.add_argument('output',type=Path) 자료 처리·인자 구성을 수행함
    args=parser.parse_args()
    source=Path(__file__).resolve().parent
    scene=json.loads((args.scene/'scene.json').read_text()) # 장면(scene)에 json.loads((args.scene/'scene.json').read_text()) 값을 저장함
    scene['images']={name:'data:image/png;base64,'+base64.b64encode((args.scene/(name+'.png')).read_bytes()).decode('ascii') for name in ['original','albedo','normals','surface','material','owners']}
    text=(source/'pixel_preview.html').read_text(encoding='utf-8')
    text=text.replace('__PIXEL_DATA__',json.dumps(scene,separators=(',',':'))) # 문자열(text)에 text.replace('__PIXEL_DATA__',json.dumps(scene,separators=(',',':'))) 값을 저장함
    text=text.replace('__PIXEL_WORKER__',(source/'pixel_worker.js').read_text(encoding='utf-8'))
    if len(text.encode())>=1000000:raise ValueError('대화 화면은 1MB보다 작아야 합니다.')
    args.output.parent.mkdir(parents=True,exist_ok=True) # args.output.parent.mkdir(parents=True,exist_ok=True) 자료 처리·인자 구성을 수행함
    args.output.write_text(text,encoding='utf-8')
    print(args.output,len(text.encode()),'bytes')

if __name__=='__main__':main() # __name__=='__main__':main() 조건에 따라 분기함
