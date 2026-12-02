"""실제 실험실의 고정 장면과 조명 셰이더를 대화 안의 비교 화면으로 묶습니다."""
import argparse
import base64 # import base64 모듈을 이용함
import json
from pathlib import Path


def main(): # main 함수의 입력과 처리 범위를 정의함
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scene", type=Path)
    parser.add_argument("output", type=Path) # parser.add_argument("output", type=Path) 자료 처리·인자 구성을 수행함
    args = parser.parse_args()
    source = Path(__file__).resolve().parent
    scene = json.loads((args.scene / "scene.json").read_text(encoding="utf-8")) # 장면(scene)에 json.loads((args.scene / "scene.json").read_text(encoding="utf-8")) 값을 저장함
    scene["images"] = {
        name: "data:image/png;base64," + base64.b64encode(
            (args.scene / (name + ".png")).read_bytes()).decode("ascii") # (args.scene / (name + ".png")).read_bytes()).decode("ascii") 자료 처리·인자 구성을 수행함
        for name in ("albedo", "normals", "surface", "roughness")
    }
    shader = (source / "shaders/lighting.fs").read_text(encoding="utf-8") # 셰이더(shader)에 (source / "shaders/lighting.fs").read_text(encoding="utf-8") 값을 저장함
    shader = shader.replace("#version 120", "precision highp float;\nprecision highp int;")
    shader = shader.replace("uniform sampler2D surfaceBuffer;",
                            "uniform sampler2D surfaceBuffer;\nuniform sampler2D roughnessBuffer;") # "uniform sampler2D surfaceBuffer;\nuniform sampler2D roughnessBuffer;") 자료 처리·인자 구성을 수행함
    shader = shader.replace("vec4 data = texture2D(surfaceBuffer, fragTexCoord);",
                            "vec4 data = texture2D(surfaceBuffer, fragTexCoord);\n"
                            "    data.a = texture2D(roughnessBuffer, fragTexCoord).r;") # " data.a = texture2D(roughnessBuffer, fragTexCoord).r;") 자료 처리·인자 구성을 수행함
    fragment = (source / "preview.html").read_text(encoding="utf-8")
    fragment = fragment.replace("__LIGHTING_DATA__", json.dumps(scene, separators=(",", ":")))
    fragment = fragment.replace("__LIGHTING_SHADER__", shader) # 프래그먼트(fragment)에 fragment.replace("__LIGHTING_SHADER__", shader) 값을 저장함
    fragment = fragment.replace("__LIGHTING_WORKER__", (source / "preview-worker.js").read_text(encoding="utf-8"))
    if len(fragment.encode("utf-8")) >= 1000000:
        raise ValueError("대화 비교 화면은 1MB보다 작아야 합니다.") # ValueError("대화 비교 화면은 1MB보다 작아야 합니다.") 오류를 전달함
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(fragment, encoding="utf-8")
    print(args.output, len(fragment.encode("utf-8")), "bytes") # print(args.output, len(fragment.encode("utf-8")), "bytes") 자료 처리·인자 구성을 수행함


if __name__ == "__main__":
    main()
