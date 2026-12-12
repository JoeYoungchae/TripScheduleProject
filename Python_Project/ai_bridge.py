"""
ai_bridge.py

Python GUI <-> 로컬 AI <-> 실제 관광지 DB <-> C 프로그램

외부 Python 패키지 설치 불필요.
Python 표준 라이브러리만 사용.
"""

import json
import urllib.request
import urllib.parse
import urllib.error
import subprocess
import os
import time
import ssl
import certifi

from pathlib import Path

import ai


# --------------------------------------------------
# 경로 설정
# --------------------------------------------------

BASE_DIR = Path(__file__).resolve().parent.parent

DATA_DIR = BASE_DIR / "data"

PLACES_FILE = DATA_DIR / "places.json"
REQUEST_FILE = DATA_DIR / "request.json"
RESPONSE_FILE = DATA_DIR / "response.json"

DATA_DIR.mkdir(parents=True, exist_ok=True)

# C 브리지 실행 파일 경로
C_BRIDGE_EXE = (
    r"C:\Users\user\source\repos\TripScheduleProject"
    r"\TripBridge\x64\Debug\bridge.exe"
)


# --------------------------------------------------
# OpenStreetMap 설정
# --------------------------------------------------

NOMINATIM_URL = (
    "https://nominatim.openstreetmap.org/search"
)

OVERPASS_URL = (
    "https://overpass.private.coffee/api/interpreter"
)

# 애플리케이션 식별 User-Agent
USER_AGENT = os.getenv(
    "OSM_USER_AGENT",
    "TripScheduleProject/1.0 (student travel planner)"
)


class BridgeError(Exception):
    pass


# --------------------------------------------------
# JSON 파일 처리
# --------------------------------------------------

def load_json(path, default=None):

    if default is None:
        default = {}

    if not path.exists():
        return default

    try:
        with open(path, "r", encoding="utf-8") as file:
            return json.load(file)

    except (json.JSONDecodeError, OSError):
        return default


def save_json(path, data):
    """파일 손상을 줄이기 위해 임시 파일 작성 후 교체"""

    temp_path = path.with_suffix(
        path.suffix + ".tmp"
    )

    with open(temp_path, "w", encoding="utf-8") as file:
        json.dump(
            data,
            file,
            ensure_ascii=False,
            indent=4
        )

    os.replace(temp_path, path)


# --------------------------------------------------
# HTTP 요청
# --------------------------------------------------

def http_get(url):
    
    request = urllib.request.Request(
        url,
        headers={
            "User-Agent": USER_AGENT
        }
    )

    try:
        with urllib.request.urlopen(
            request,
            timeout=30,
            context=ssl.create_default_context(
                cafile=certifi.where()
            )
        ) as response:

            return json.loads(
                response.read().decode("utf-8")
            )

    except urllib.error.URLError as error:
        raise BridgeError(
            f"장소 검색 서버에 연결할 수 없습니다: {error}"
        ) from error


def http_post(url, data):
    
    request = urllib.request.Request(
        url,
        data=data.encode("utf-8"),
        headers={
            "User-Agent": USER_AGENT,
            "Content-Type": "application/x-www-form-urlencoded"
        },
        method="POST"
    )

    try:
        with urllib.request.urlopen(
            request,
            timeout=90,
            context=ssl.create_default_context(
                cafile=certifi.where()
            )
        ) as response:

            return json.loads(
                response.read().decode("utf-8")
            )

    except urllib.error.URLError as error:
        raise BridgeError(
            f"관광지 데이터 검색 실패: {error}"
        ) from error


# --------------------------------------------------
# 지역 검색
# --------------------------------------------------

def geocode_region(country, region):
    """
    국가와 지역을 검색하여 위치 범위를 가져온다.
    """

    query = f"{region}, {country}"

    params = urllib.parse.urlencode({
        "q": query,
        "format": "jsonv2",
        "limit": 1
    })

    results = http_get(
        NOMINATIM_URL + "?" + params
    )

    if not results:
        raise BridgeError(
            f"지역을 찾을 수 없습니다: {query}"
        )

    result = results[0]

    bbox = result.get("boundingbox")

    if not bbox or len(bbox) != 4:
        raise BridgeError(
            "해당 지역의 위치 범위를 가져오지 못했습니다."
        )

    return {
        "name": result.get("display_name", query),
        "south": float(bbox[0]),
        "north": float(bbox[1]),
        "west": float(bbox[2]),
        "east": float(bbox[3])
    }


# --------------------------------------------------
# 관광지 유형 분류
# --------------------------------------------------

def classify_place(tags):

    tourism = tags.get("tourism", "")
    historic = tags.get("historic", "")
    leisure = tags.get("leisure", "")
    amenity = tags.get("amenity", "")

    if tourism in ["museum", "gallery"]:
        return "박물관"

    if tourism in ["attraction", "theme_park"]:
        return "관광"

    if tourism in ["viewpoint"]:
        return "전망"

    if tourism in ["zoo", "aquarium"]:
        return "체험"

    if historic:
        return "역사"

    if leisure == "park":
        return "자연"

    if amenity in ["arts_centre", "theatre"]:
        return "문화"

    return "기타"


# --------------------------------------------------
# OpenStreetMap 관광지 검색
# --------------------------------------------------

def fetch_real_places(country, region, limit=50):
    """
    OpenStreetMap Overpass에서 실제 등록된
    관광지 및 명소 정보를 가져온다.

    최초 검색에는 인터넷이 필요하다.
    """

    location = geocode_region(country, region)

    south = location["south"]
    north = location["north"]
    west = location["west"]
    east = location["east"]

    bbox = (
        f"{south},{west},{north},{east}"
    )

    query = f"""
    [out:json][timeout:60];
    (
      node["tourism"~"^(attraction|museum|gallery|viewpoint|zoo|aquarium|theme_park)$"]({bbox});
      way["tourism"~"^(attraction|museum|gallery|viewpoint|zoo|aquarium|theme_park)$"]({bbox});
      relation["tourism"~"^(attraction|museum|gallery|viewpoint|zoo|aquarium|theme_park)$"]({bbox});

      node["historic"]({bbox});
      way["historic"]({bbox});

      node["leisure"="park"]({bbox});
      way["leisure"="park"]({bbox});
    );
    out center tags;
    """

    encoded = urllib.parse.urlencode({
        "data": query
    })

    result = http_post(
        OVERPASS_URL,
        encoded
    )

    places = []

    for element in result.get("elements", []):

        tags = element.get("tags", {})

        name = tags.get("name")

        if not name:
            continue

        if element.get("type") == "node":

            latitude = element.get("lat")
            longitude = element.get("lon")

        else:

            center = element.get("center", {})

            latitude = center.get("lat")
            longitude = center.get("lon")

        if latitude is None or longitude is None:
            continue

        place_id = (
            f"osm_{element['type']}_{element['id']}"
        )

        address_parts = []

        for key in [
            "addr:city",
            "addr:district",
            "addr:street",
            "addr:housenumber"
        ]:

            if tags.get(key):
                address_parts.append(tags[key])

        places.append({

            "id": place_id,

            "name": name,

            "country": country,

            "region": region,

            "category": classify_place(tags),

            "address": ", ".join(address_parts),

            "latitude": float(latitude),

            "longitude": float(longitude),

            "estimated_cost": 0,

            "source": "OpenStreetMap",

            "source_id": place_id,

            "maps_url": (
                "https://www.openstreetmap.org/"
                f"{element['type']}/{element['id']}"
            )

        })

    # 중복 제거
    unique = {}

    for place in places:
        unique[place["id"]] = place

    places = list(unique.values())

    return places[:limit]


# --------------------------------------------------
# 관광지 데이터베이스
# --------------------------------------------------

def load_place_database():

    data = load_json(
        PLACES_FILE,
        {"places": []}
    )

    if isinstance(data, list):
        return data

    return data.get("places", [])


def save_place_database(places):

    save_json(
        PLACES_FILE,
        {
            "source": "OpenStreetMap",
            "license": "ODbL",
            "attribution": "© OpenStreetMap contributors",
            "places": places
        }
    )


def search_places(
    country,
    region,
    refresh=False,
    limit=50
):
    """
    지역에 맞는 관광지 검색.

    1. places.json 검색
    2. 데이터가 없으면 OSM 검색
    3. 검색 결과 저장
    """

    database = load_place_database()

    matched = [
        place
        for place in database
        if place.get("country", "").casefold()
        == country.casefold()
        and place.get("region", "").casefold()
        == region.casefold()
    ]

    if matched and not refresh:
        return matched[:limit]

    # 공공 서버 요청 과다 방지
    # 검색은 사용자가 직접 실행할 때만 수행
    time.sleep(1.1)

    new_places = fetch_real_places(
        country,
        region,
        limit
    )

    if not new_places:
        raise BridgeError(
            "해당 지역에서 관광지를 찾지 못했습니다."
        )

    # 기존 지역 데이터 교체, 다른 지역 데이터 유지
    database = [
        place
        for place in database
        if not (
            place.get("country", "").casefold()
            == country.casefold()
            and place.get("region", "").casefold()
            == region.casefold()
        )
    ]

    database.extend(new_places)

    save_place_database(database)

    return new_places


# --------------------------------------------------
# AI 여행 일정 생성
# --------------------------------------------------

def generate_trip(trip, refresh_places=False):
    """
    GUI에서 호출하는 메인 함수.

    trip:
    {
        "country": "일본",
        "region": "도쿄",
        "start_date": "2026-12-20",
        "end_date": "2026-12-22",
        "people": 2,
        "budget": 300000,
        "preferences": ["관광", "맛집"],
        "request": "대중교통 위주"
    }
    """

    country = trip.get("country")
    region = trip.get("region")

    if not country or not region:
        raise ValueError(
            "국가와 지역을 입력해야 합니다."
        )

    print("[1] 관광지 검색 시작")

    places = search_places(
        country,
        region,
        refresh=refresh_places
    )

    print("[2] 관광지 검색 완료")
    print("검색된 관광지 수:", len(places))

    print("[3] Ollama 연결 확인")

    ai.check_ollama()

    print("[4] Ollama 연결 성공")
    print("[5] AI 일정 생성 시작")

    result = ai.generate_itinerary(
        trip,
        places
    )
    print("[6] AI 일정 생성 완료")
    
    
    # GUI 및 C에서 공통으로 사용하는 결과 구조
    output = {
        "success": True,
        "trip": trip,
        "summary": result.get("summary", ""),
        "days": result["days"],
        "total_estimated_cost": result[
            "total_estimated_cost"
        ],
        "budget": result["budget"],
        "budget_exceeded": result[
            "budget_exceeded"
        ],
        "place_count": result["place_count"],
        "source": "OpenStreetMap"
    }

    return output


# --------------------------------------------------
# C 프로그램 전달용 JSON 생성
# --------------------------------------------------


def convert_to_c_format(result):
    """
    AI 결과를 C 프로그램이 처리하기 쉬운
    일정 배열 형식으로 변환한다.

    장소명이나 주소가 AI 결과에 누락된 경우
    실제 관광지 데이터베이스에서 가져온다.
    """

    schedules = []
    schedule_id = 1

    # 실제 관광지 데이터베이스 불러오기
    places = load_place_database()

    place_map = {
        str(place["id"]): place
        for place in places
    }

    for day in result.get("days", []):

        current_date = day.get("date")

        if not current_date:
            raise BridgeError("일정 날짜가 누락되었습니다.")

        for item in day.get("items", []):

            place_id = str(item.get("place_id", ""))

            if not place_id:
                raise BridgeError("일정에 장소 ID가 없습니다.")

            # 관광지 DB에서 실제 장소 정보 검색
            place_info = place_map.get(place_id, {})

            # AI 결과의 장소명 우선 사용
            place_name = (
                item.get("place_name")
                or item.get("place")
                or item.get("name")
                or place_info.get("name:ko")
                or place_info.get("name")
            )

            if not place_name:
                raise BridgeError(
                    f"장소명을 찾을 수 없습니다: {place_id}"
                )

            # 주소도 AI 결과에 없으면 DB에서 가져옴
            address = (
                item.get("address")
                or place_info.get("address:ko")
                or place_info.get("address", "")
            )

            schedules.append({

                "id": schedule_id,

                "date": current_date,

                "time": item.get("start_time", ""),

                "end_time": item.get("end_time", ""),

                "place_id": place_id,

                "place": place_name,

                "address": address,

                "activity": item.get("activity", ""),

                "estimated_cost": item.get(
                    "estimated_cost", 0
                ),

                "latitude": (
                    item.get("latitude")
                    if item.get("latitude") is not None
                    else place_info.get("latitude")
                ),

                "longitude": (
                    item.get("longitude")
                    if item.get("longitude") is not None
                    else place_info.get("longitude")
                )

            })

            schedule_id += 1

    return {
        "action": "import_ai_schedule",

        "trip": result["trip"],

        "schedules": schedules,

        "total_estimated_cost": result[
            "total_estimated_cost"
        ],

        "budget": result["budget"],

        "budget_exceeded": result[
            "budget_exceeded"
        ]
    }



def export_to_c(result):

    request_data = convert_to_c_format(
        result
    )

    save_json(
        REQUEST_FILE,
        request_data
    )

    return str(REQUEST_FILE)


# --------------------------------------------------
# 저장된 일정 관리 및 직접 일정 추가
# --------------------------------------------------

def run_schedule_action(action, **data):
    """
    일정 관리 명령을 C 브릿지에 전달하고 결과를 반환한다.
    """

    request_data = {
        "action": action,
        **data
    }

    save_json(REQUEST_FILE, request_data)

    return invoke_c_executable(
        C_BRIDGE_EXE,
        REQUEST_FILE,
        RESPONSE_FILE
    )


def get_saved_schedules():
    """저장된 일정 전체 조회"""

    response = run_schedule_action("list_schedules")

    return response.get("schedules", [])


def add_manual_schedule(schedule):
    """사용자가 직접 입력한 일정 추가"""

    return run_schedule_action(
        "add_schedule",
        schedule=schedule
    )


def update_saved_schedule(schedule_id, schedule):
    """기존 일정 수정"""

    return run_schedule_action(
        "update_schedule",
        schedule_id=schedule_id,
        schedule=schedule
    )


def delete_saved_schedule(schedule_id):
    """기존 일정 삭제"""

    return run_schedule_action(
        "delete_schedule",
        schedule_id=schedule_id
    )


# --------------------------------------------------
# C 실행 파일 호출
# --------------------------------------------------

def invoke_c_executable(
    executable_path,
    request_path=None,
    response_path=None
):
    """
    C bridge 실행 파일 호출.

    C 프로그램은 다음 인자를 지원해야 한다.

    bridge.exe --input request.json --output response.json

    주의:
    기존 콘솔 main.exe가 아니라
    JSON 입출력을 구현한 bridge.exe를 지정해야 한다.
    """

    executable_path = Path(executable_path)

    request_path = Path(
        request_path or REQUEST_FILE
    )

    response_path = Path(
        response_path or RESPONSE_FILE
    )

    if not executable_path.exists():
        raise BridgeError(
            f"C 실행 파일을 찾을 수 없습니다: {executable_path}"
        )

    if not request_path.exists():
        raise BridgeError(
            "C 프로그램에 전달할 JSON이 없습니다."
        )

    command = [
        str(executable_path),
        "--input",
        str(request_path.resolve()),
        "--output",
        str(response_path.resolve())
    ]

    try:
        process = subprocess.run(
            command,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=60,
            check=False,
            cwd=BASE_DIR
        )

    except subprocess.TimeoutExpired as error:
        raise BridgeError(
            "C 프로그램 실행 시간이 초과되었습니다."
        ) from error

    if process.returncode != 0:
        raise BridgeError(
            "C 프로그램 실행 실패:\n"
            + process.stderr
        )

    if not response_path.exists():
        raise BridgeError(
            "C 프로그램의 응답 JSON이 생성되지 않았습니다."
        )

    response = load_json(response_path)

    if not response.get("success", False):
        raise BridgeError(
            response.get("error", "C 프로그램 처리 실패")
        )

    return response


# --------------------------------------------------
# 단독 테스트
# --------------------------------------------------

if __name__ == "__main__":

    sample_trip = {
        "country": "일본",
        "region": "도쿄",
        "start_date": "2026-12-20",
        "end_date": "2026-12-21",
        "people": 2,
        "budget": 300000,
        "preferences": ["관광", "역사"],
        "request": "관광 명소 중심으로 여행"
    }

    try:

        result = generate_trip(sample_trip)

        print(
            json.dumps(
                result,
                ensure_ascii=False,
                indent=4
            )
        )

        request_file = export_to_c(result)

        print("\nC 전달용 JSON 생성 완료:")
        print(request_file)
        
        # C 프로그램 실행
        print("\nC 프로그램 실행 중...")

        response = invoke_c_executable(
            C_BRIDGE_EXE,
            REQUEST_FILE,
            RESPONSE_FILE
        )

        print("\nC 프로그램 실행 결과:")
        print(json.dumps(
            response,
            ensure_ascii=False,
            indent=4
        ))

    except Exception as error:
        import traceback
        traceback.print_exc()