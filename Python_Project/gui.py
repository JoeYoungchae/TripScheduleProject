import tkinter as tk
from tkinter import messagebox
import threading

from ai_bridge import (
    generate_trip,
    export_to_c,
    invoke_c_executable,
    C_BRIDGE_EXE,
    REQUEST_FILE,
    RESPONSE_FILE
)


# ==================================
# 기본 GUI 설정
# ==================================

window = tk.Tk()
window.title("TripScheduleProgram - 여행 일정 관리 프로그램")
window.geometry("700x600")
window.configure(bg="white")
window.resizable(False, False)


# ==================================
# 제목
# ==================================

title = tk.Label(
    window,
    text="여행 일정 관리하기",
    font=("맑은 고딕", 20, "bold"),
    bg="white"
)
title.pack(pady=(15, 5))


guide = tk.Label(
    window,
    text="날짜: YYYY-MM-DD  |  인원: 숫자만 입력  |  예산: 원 단위 숫자만 입력",
    font=("맑은 고딕", 9),
    bg="white",
    fg="gray"
)
guide.pack(pady=5)


# ==================================
# 입력 영역
# ==================================

input_frame = tk.Frame(
    window,
    bg="white",
    padx=20,
    pady=5
)
input_frame.pack(padx=30, pady=5)


# 국가
tk.Label(
    input_frame,
    text="여행 국가",
    bg="white",
    font=("맑은 고딕", 11)
).grid(row=0, column=0, sticky="w", pady=7)

country_entry = tk.Entry(input_frame, width=30)
country_entry.grid(row=0, column=1, padx=10)


# 지역
tk.Label(
    input_frame,
    text="여행 지역",
    bg="white",
    font=("맑은 고딕", 11)
).grid(row=1, column=0, sticky="w", pady=7)

region_entry = tk.Entry(input_frame, width=30)
region_entry.grid(row=1, column=1, padx=10)


# 여행 시작일
tk.Label(
    input_frame,
    text="여행 시작일",
    bg="white",
    font=("맑은 고딕", 11)
).grid(row=2, column=0, sticky="w", pady=7)

start_date_entry = tk.Entry(input_frame, width=30)
start_date_entry.grid(row=2, column=1, padx=10)


# 여행 종료일
tk.Label(
    input_frame,
    text="여행 종료일",
    bg="white",
    font=("맑은 고딕", 11)
).grid(row=3, column=0, sticky="w", pady=7)

end_date_entry = tk.Entry(input_frame, width=30)
end_date_entry.grid(row=3, column=1, padx=10)


# 여행 인원
tk.Label(
    input_frame,
    text="여행 인원",
    bg="white",
    font=("맑은 고딕", 11)
).grid(row=4, column=0, sticky="w", pady=7)

people_entry = tk.Entry(input_frame, width=30)
people_entry.grid(row=4, column=1, padx=10)


# 예산
tk.Label(
    input_frame,
    text="총 예산 (원)",
    bg="white",
    font=("맑은 고딕", 11)
).grid(row=5, column=0, sticky="w", pady=7)

budget_entry = tk.Entry(input_frame, width=30)
budget_entry.grid(row=5, column=1, padx=10)


# ==================================
# 여행 테마
# ==================================

tk.Label(
    input_frame,
    text="여행 테마",
    bg="white",
    font=("맑은 고딕", 11)
).grid(row=6, column=0, sticky="w", pady=10)

theme_frame = tk.Frame(input_frame, bg="white")
theme_frame.grid(row=6, column=1, sticky="w", padx=10)


healing_var = tk.IntVar()
tourism_var = tk.IntVar()
food_var = tk.IntVar()
shopping_var = tk.IntVar()


tk.Checkbutton(
    theme_frame,
    text="힐링",
    variable=healing_var,
    bg="white"
).pack(side="left")

tk.Checkbutton(
    theme_frame,
    text="관광",
    variable=tourism_var,
    bg="white"
).pack(side="left", padx=5)

tk.Checkbutton(
    theme_frame,
    text="맛집",
    variable=food_var,
    bg="white"
).pack(side="left", padx=5)

tk.Checkbutton(
    theme_frame,
    text="쇼핑",
    variable=shopping_var,
    bg="white"
).pack(side="left", padx=5)


# ==================================
# 상태 표시
# ==================================

status_label = tk.Label(
    window,
    text="",
    font=("맑은 고딕", 9),
    bg="white",
    fg="blue"
)
status_label.pack(pady=5)


# ==================================
# AI 일정 생성 작업
# ==================================

def generate_schedule_thread(trip):

    try:
        print("[1] AI 일정 생성 시작")

        result = generate_trip(trip)

        print("[2] AI 일정 생성 완료")

        print("[3] C 전달용 JSON 생성 시작")

        export_to_c(result)

        print("[4] JSON 생성 완료")

        print("[5] C 프로그램 실행 시작")

        response = invoke_c_executable(
            C_BRIDGE_EXE,
            REQUEST_FILE,
            RESPONSE_FILE
        )

        print("[6] C 프로그램 실행 완료")
        print("C 응답:", response)

        window.after(
            0,
            lambda: show_result(result, response)
        )

    except Exception as error:

        print("[오류 발생]", repr(error))

        window.after(
            0,
            lambda msg=str(error): show_error(msg)
        )


# ==================================
# 일정 생성 버튼 기능
# ==================================

def create_schedule():

    country = country_entry.get().strip()
    region = region_entry.get().strip()
    start_date = start_date_entry.get().strip()
    end_date = end_date_entry.get().strip()
    people = people_entry.get().strip()
    budget = budget_entry.get().strip()

    # 여행 테마
    themes = []

    if healing_var.get():
        themes.append("힐링")

    if tourism_var.get():
        themes.append("관광")

    if food_var.get():
        themes.append("맛집")

    if shopping_var.get():
        themes.append("쇼핑")

    # 빈칸 확인
    if not all([
        country,
        region,
        start_date,
        end_date,
        people,
        budget
    ]):
        messagebox.showwarning(
            "입력 오류",
            "모든 항목을 입력해주세요."
        )
        return

    # 숫자 확인
    try:
        people = int(people)
        budget = int(budget.replace(",", ""))

    except ValueError:
        messagebox.showwarning(
            "입력 오류",
            "인원과 예산은 숫자로 입력해주세요."
        )
        return

    if people <= 0 or budget <= 0:
        messagebox.showwarning(
            "입력 오류",
            "인원과 예산은 0보다 커야 합니다."
        )
        return

    # AI에 전달할 여행 정보
    trip = {
        "country": country,
        "region": region,
        "start_date": start_date,
        "end_date": end_date,
        "people": people,
        "budget": budget,
        "preferences": themes,
        "request": "선택한 여행 테마를 중심으로 여행 일정 생성"
    }

    # 버튼 비활성화
    create_button.config(
        state="disabled",
        text="AI 일정 생성 중..."
    )

    status_label.config(
        text="AI가 여행 일정을 생성하고 있습니다. 잠시 기다려주세요."
    )

    # 별도 스레드에서 AI 및 C 프로그램 실행
    threading.Thread(
        target=generate_schedule_thread,
        args=(trip,),
        daemon=True
    ).start()


# ==================================
# 일정 생성 결과 표시
# ==================================

def show_result(result, response):

    create_button.config(
        state="normal",
        text="여행 일정 생성"
    )

    status_label.config(
        text="여행 일정 생성 작업이 완료되었습니다."
    )

    result_window = tk.Toplevel(window)
    result_window.title("AI 여행 일정")
    result_window.geometry("700x500")
    result_window.configure(bg="white")

    tk.Label(
        result_window,
        text="AI 여행 일정 생성 결과",
        font=("맑은 고딕", 16, "bold"),
        bg="white"
    ).pack(pady=10)

    text_frame = tk.Frame(result_window)
    text_frame.pack(
        fill="both",
        expand=True,
        padx=15,
        pady=10
    )

    scrollbar = tk.Scrollbar(text_frame)
    scrollbar.pack(side="right", fill="y")

    result_text = tk.Text(
        text_frame,
        font=("맑은 고딕", 10),
        wrap="word",
        yscrollcommand=scrollbar.set
    )
    result_text.pack(fill="both", expand=True)

    scrollbar.config(command=result_text.yview)

    result_text.insert(
        "end",
        f"여행 요약: {result.get('summary', '')}\n\n"
    )

    for day in result.get("days", []):

        result_text.insert(
            "end",
            f"【 {day.get('date', '')} 】\n"
        )

        for item in day.get("items", []):

            result_text.insert(
                "end",
                f"시간: {item.get('start_time', '')}"
                f" ~ {item.get('end_time', '')}\n"
            )

            result_text.insert(
                "end",
                f"장소: {item.get('place_name', '')}\n"
            )

            result_text.insert(
                "end",
                f"활동: {item.get('activity', '')}\n"
            )

            result_text.insert(
                "end",
                f"예상 경비: {item.get('estimated_cost', 0):,}원\n\n"
            )

    result_text.insert(
        "end",
        f"\n예상 총경비: "
        f"{result.get('total_estimated_cost', 0):,}원\n"
    )

    result_text.insert(
        "end",
        f"예산: {result.get('budget', 0):,}원\n"
    )

    result_text.insert(
        "end",
        f"\nC 프로그램 저장 결과: "
        f"{'성공' if response.get('success') else '실패'}\n"
    )

    result_text.config(state="disabled")


# ==================================
# 오류 표시
# ==================================

def show_error(error):

    create_button.config(
        state="normal",
        text="여행 일정 생성"
    )

    status_label.config(
        text="일정 생성에 실패했습니다."
    )

    messagebox.showerror(
        "일정 생성 오류",
        str(error)
    )


# ==================================
# 일정 생성 버튼
# ==================================

create_button = tk.Button(
    window,
    text="여행 일정 생성",
    font=("맑은 고딕", 12, "bold"),
    bg="#4A90E2",
    fg="white",
    width=20,
    height=2,
    command=create_schedule
)

create_button.pack(pady=10)


# ==================================
# GUI 실행
# ==================================

window.mainloop()