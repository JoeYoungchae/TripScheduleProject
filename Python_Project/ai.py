"""
ai.py
무료 로컬 AI 기반 여행 일정 생성 모듈

필요 조건:
- Ollama 설치
- ollama pull llama3.2:3b
- Ollama 로컬 서버 실행
"""

import json
import os
import urllib.request
import urllib.error
from datetime import date, timedelta


OLLAMA_URL = os.getenv(
    "OLLAMA_URL",
    "http://localhost:11434/api/chat"
)

MODEL_NAME = os.getenv(
    "OLLAMA_MODEL",
    "llama3.2:3b"
)

TIMEOUT = 300

class AIError(Exception):
    """AI 실행 관련 오류"""
    pass


def check_ollama():
    """Ollama 서버 연결 확인"""

    try:
        url = OLLAMA_URL.replace("/api/chat", "/api/tags")

        request = urllib.request.Request(url)

        with urllib.request.urlopen(
            request, timeout=5
        ) as response:
            data = json.loads(response.read().decode("utf-8"))

        models = [
            item.get("name", "")
            for item in data.get("models", [])
        ]

        if not any(
            name == MODEL_NAME
            or name.startswith(MODEL_NAME + ":")
            for name in models
        ):
            raise AIError(
                f"모델이 설치되어 있지 않습니다: {MODEL_NAME}\n"
                f"터미널에서 ollama pull {MODEL_NAME}을 실행하세요."
            )

        return True

    except urllib.error.URLError as error:
        raise AIError(
            "Ollama 서버에 연결할 수 없습니다.\n"
            "Ollama 프로그램이 실행 중인지 확인하세요."
        ) from error


def _call_local_ai(system_prompt, user_prompt):
    """Ollama 로컬 API 호출"""

    payload = {
        "model": MODEL_NAME,
        "messages": [
            {
                "role": "system",
                "content": system_prompt
            },
            {
                "role": "user",
                "content": user_prompt
            }
        ],
        "stream": False,
        "format": "json",
        "options": {
            "temperature": 0.2
        }
    }

    request = urllib.request.Request(
        OLLAMA_URL,
        data=json.dumps(
            payload,
            ensure_ascii=False
        ).encode("utf-8"),
        headers={
            "Content-Type": "application/json"
        },
        method="POST"
    )

    try:
        with urllib.request.urlopen(
            request, timeout=TIMEOUT
        ) as response:
            result = json.loads(
                response.read().decode("utf-8")
            )

        content = result.get(
            "message", {}
        ).get("content", "")

        if not content:
            raise AIError("AI 응답이 비어 있습니다.")

        return json.loads(content)

    except urllib.error.URLError as error:
        raise AIError(
            f"AI 서버 요청 실패: {error}"
        ) from error

    except json.JSONDecodeError as error:
        raise AIError(
            "AI 응답을 JSON으로 변환하지 못했습니다."
        ) from error


def _validate_trip(trip):
    """여행 입력값 검증"""

    required = [
        "country",
        "region",
        "start_date",
        "end_date"
    ]

    for field in required:
        if not trip.get(field):
            raise ValueError(
                f"필수 여행 정보가 없습니다: {field}"
            )

    try:
        start = date.fromisoformat(
            trip["start_date"]
        )

        end = date.fromisoformat(
            trip["end_date"]
        )

    except ValueError as error:
        raise ValueError(
            "날짜 형식은 YYYY-MM-DD이어야 합니다."
        ) from error

    if end < start:
        raise ValueError(
            "종료일은 시작일보다 빠를 수 없습니다."
        )

    days = (end - start).days + 1

    if days > 14:
        raise ValueError(
            "한 번에 최대 14일의 일정을 생성할 수 있습니다."
        )

    people = int(trip.get("people", 1))

    if not 1 <= people <= 30:
        raise ValueError("여행 인원은 1~30명이어야 합니다.")

    budget = float(trip.get("budget", 0))

    if budget < 0:
        raise ValueError("예산은 음수일 수 없습니다.")

    trip["people"] = people
    trip["budget"] = budget

    return days


def _build_prompt(trip, places, days):
    """AI에게 전달할 여행 조건 및 장소 데이터"""

    place_data = []
    places = places[:15]

    for place in places:
        place_data.append({
            "id": place["id"],
            "name": place.get("name:ko") or place["name"],
            "category": place.get("category", "기타"),
            "address": place.get("address:ko") or place.get("address", ""),
            "latitude": place.get("latitude"),
            "longitude": place.get("longitude"),
            "estimated_cost": place.get(
                "estimated_cost", 0
            )
        })

    system_prompt = """
당신은 여행 일정 전문 AI입니다.

반드시 제공된 관광지 데이터만 사용하여
여행 일정을 작성하세요.

중요 규칙:
1. 제공되지 않은 관광지 ID를 만들지 마세요.
2. 관광지 이름이나 주소를 임의로 만들지 마세요.
3. place_id는 입력받은 ID 중에서만 선택하세요.
4. 하루 일정은 현실적인 시간 순서로 구성하세요.
5. 같은 장소를 불필요하게 반복하지 마세요.
6. 예산을 고려하세요.
7. 입력된 여행 취향을 반영하세요.
8. JSON 이외의 문장은 출력하지 마세요.
9. place_id는 관광지 데이터베이스에 있는 id 값을
   문자 하나도 변경하지 않고 그대로 복사하세요.
10. place_id는 반드시 문자열로 출력하세요.
11. 데이터베이스에 없는 ID는 절대 사용하지 마세요.
12. 장소를 선택할 때 관광지 이름이 아닌 ID를 기준으로 선택하세요.

출력 형식:

{
  "days": [
    {
      "date": "YYYY-MM-DD",
      "items": [
        {
          "place_id": "장소 ID",
          "start_time": "09:00",
          "end_time": "10:30",
          "activity": "활동 설명",
          "estimated_cost": 10000
        }
      ]
    }
  ],
  "summary": "전체 일정 설명"
}
"""

    user_prompt = f"""
다음 조건에 맞는 여행 일정을 생성하세요.

[여행 정보]
국가: {trip["country"]}
지역: {trip["region"]}
시작일: {trip["start_date"]}
종료일: {trip["end_date"]}
여행 일수: {days}일
인원: {trip["people"]}명
총예산: {trip["budget"]}
여행 취향: {trip.get("preferences", [])}
추가 요청: {trip.get("request", "")}

[실제 관광지 데이터베이스]
{json.dumps(place_data, ensure_ascii=False)}

위 장소 목록에서만 선택하여
날짜별 여행 일정을 만들어 주세요.

하루에 2~4개 장소를 추천하고,
각 장소의 체류 시간을 고려해 주세요.

장소별 예상 비용은 여행 인원 전체 기준으로
작성해 주세요.

무료 장소는 0원으로 작성해도 됩니다.
"""

    return system_prompt, user_prompt


def _validate_result(result, trip, places, days):
    """AI 결과의 장소 ID, 날짜, 시간 검증"""

    if not isinstance(result, dict):
        raise AIError("AI 결과 형식이 올바르지 않습니다.")

    if not isinstance(result.get("days"), list):
        raise AIError("일정 목록이 없습니다.")

    place_map = {
        str(place["id"]): place
        for place in places
    }

    start = date.fromisoformat(trip["start_date"])

    expected_dates = {
        (start + timedelta(days=i)).isoformat()
        for i in range(days)
    }

    seen_dates = set()
    seen_places = set()
    total_cost = 0

    for day in result["days"]:

        current_date = day.get("date")

        if current_date not in expected_dates:
            raise AIError(
                f"잘못된 일정 날짜: {current_date}"
            )

        if current_date in seen_dates:
            raise AIError(
                f"날짜가 중복되었습니다: {current_date}"
            )

        seen_dates.add(current_date)

        items = day.get("items", [])

        if not isinstance(items, list):
            raise AIError("일정 항목 형식이 잘못되었습니다.")

        previous_end = None

        for item in items:

            place_id = str(item.get("place_id", ""))

            if place_id not in place_map:
                raise AIError(
                    f"데이터베이스에 없는 장소입니다: {place_id}"
                )

            if place_id in seen_places:
                raise AIError(
                    f"장소가 중복되었습니다: {place_id}"
                )

            seen_places.add(place_id)

            start_time = item.get("start_time", "")
            end_time = item.get("end_time", "")

            try:
                from datetime import time

                start_value = time.fromisoformat(start_time)
                end_value = time.fromisoformat(end_time)

            except ValueError as error:
                raise AIError("시간 형식이 잘못되었습니다.") from error

            if end_value <= start_value:
                raise AIError("종료 시간은 시작 시간보다 늦어야 합니다.")

            if previous_end and start_value < previous_end:
                raise AIError("일정 시간이 서로 겹칩니다.")

            previous_end = end_value

            cost = float(item.get("estimated_cost", 0))

            if cost < 0:
                raise AIError("예상 비용이 음수입니다.")

            item["estimated_cost"] = cost
            item["place_id"] = place_id

            # 장소명과 주소는 AI가 아니라 실제 DB에서 가져옴
            place = place_map[place_id]

            item["place_name"] = (
                place.get("name:ko") or place["name"]
            )
            item["address"] = (
                place.get("address:ko") or place.get("address", "")
            )
            item["latitude"] = place.get("latitude")
            item["longitude"] = place.get("longitude")

            total_cost += cost

    if seen_dates != expected_dates:
        raise AIError("일부 날짜의 일정이 누락되었습니다.")

    result["total_estimated_cost"] = total_cost
    result["budget"] = trip["budget"]
    result["budget_exceeded"] = (
        total_cost > trip["budget"]
        if trip["budget"] > 0
        else False
    )

    result["place_count"] = len(seen_places)

    return result


def generate_itinerary(trip, places):
    """
    여행 일정 생성 메인 함수

    trip 예시:
    {
        "country": "일본",
        "region": "도쿄",
        "start_date": "2026-12-20",
        "end_date": "2026-12-22",
        "people": 2,
        "budget": 300000,
        "preferences": ["관광", "맛집"],
        "request": "대중교통 위주로 여행"
    }

    places: 실제 관광지 데이터베이스 목록
    """

    days = _validate_trip(trip)

    if not places:
        raise AIError(
            "사용 가능한 관광지가 없습니다."
        )

    if len(places) < 2:
        raise AIError(
            "일정을 만들기 위한 관광지가 부족합니다."
        )

    system_prompt, user_prompt = _build_prompt(
        trip, places, days
    )

    result = _call_local_ai(
        system_prompt,
        user_prompt
    )

    return _validate_result(
        result,
        trip,
        places,
        days
    )
