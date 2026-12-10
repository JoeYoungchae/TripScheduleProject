from tkinter import *
from tkinter import messagebox

window = Tk()
window.title("TripScheduleProgram - 여행 일정 관리 프로그램")
window.geometry("700x500")
window.configure(bg="white")
window.resizable(False, False)

# 제목
title = Label(
    window,
    text="여행 일정 관리하기",
    font=("맑은 고딕", 20, "bold"),
    bg="white"
)
title.pack(pady=20)

# 입력 안내
guide = Label(
    window,
    text="날짜: YYYY-MM-DD  |  인원: 숫자만 입력  |  예산: 원 단위 숫자만 입력",
    font=("맑은 고딕", 9),
    bg="white",
    fg="gray"
)
guide.pack()

# 입력 영역
input_frame = Frame(window, bg="white", padx=20, pady=20)
input_frame.pack(padx=30, pady=10, fill="both")

# 국가
Label(input_frame, text="여행 국가", bg="white", font=("맑은 고딕", 11)).grid(row=0, column=0, sticky="w", pady=8)
country_entry = Entry(input_frame, width=30)
country_entry.grid(row=0, column=1, padx=10)

# 지역
Label(input_frame, text="여행 지역", bg="white", font=("맑은 고딕", 11)).grid(row=1, column=0, sticky="w", pady=8)
region_entry = Entry(input_frame, width=30)
region_entry.grid(row=1, column=1, padx=10)

# 여행 시작일
Label(input_frame, text="여행 시작일", bg="white", font=("맑은 고딕", 11)).grid(row=2, column=0, sticky="w", pady=8)
start_date_entry = Entry(input_frame, width=30)
start_date_entry.grid(row=2, column=1, padx=10)

# 여행 종료일
Label(input_frame, text="여행 종료일", bg="white", font=("맑은 고딕", 11)).grid(row=3, column=0, sticky="w", pady=8)
end_date_entry = Entry(input_frame, width=30)
end_date_entry.grid(row=3, column=1, padx=10)

# 인원
Label(input_frame, text="여행 인원", bg="white", font=("맑은 고딕", 11)).grid(row=4, column=0, sticky="w", pady=8)
people_entry = Entry(input_frame, width=30)
people_entry.grid(row=4, column=1, padx=10)

# 예산
Label(input_frame, text="총 예산 (원)", bg="white", font=("맑은 고딕", 11)).grid(row=5, column=0, sticky="w", pady=8)
budget_entry = Entry(input_frame, width=30)
budget_entry.grid(row=5, column=1, padx=10)

# 여행 테마
Label(
    input_frame,
    text="여행 테마",
    bg="white",
    font=("맑은 고딕", 11)
).grid(row=6, column=0, sticky="w", pady=10)

# 테마 체크박스 영역
theme_frame = Frame(input_frame, bg="white")
theme_frame.grid(row=6, column=1, sticky="w", padx=10)

# 테마 선택 변수
healing_var = IntVar()
tourism_var = IntVar()
food_var = IntVar()
shopping_var = IntVar()

# 체크박스
Checkbutton(theme_frame, text="힐링", variable=healing_var, bg="white").pack(side="left")
Checkbutton(theme_frame, text="관광", variable=tourism_var, bg="white").pack(side="left", padx=10)
Checkbutton(theme_frame, text="맛집", variable=food_var, bg="white").pack(side="left", padx=10)
Checkbutton(theme_frame, text="쇼핑", variable=shopping_var, bg="white").pack(side="left", padx=10)

# 여행 일정 생성 버튼 기능
def create_schedule():

    # 입력값 가져오기
    country = country_entry.get().strip()
    region = region_entry.get().strip()
    people = people_entry.get().strip()
    budget = budget_entry.get().strip()
    start_date = start_date_entry.get().strip()
    end_date = end_date_entry.get().strip()

    # 선택한 여행 테마 가져오기
    themes = []

    if healing_var.get() == 1:
        themes.append("힐링")

    if tourism_var.get() == 1:
        themes.append("관광")

    if food_var.get() == 1:
        themes.append("맛집")

    if shopping_var.get() == 1:
        themes.append("쇼핑")

    # 빈칸 확인
    if (country == "" or region == "" or start_date == "" or end_date == "" or people == "" or budget == ""):
        messagebox.showwarning("입력 오류", "모든 항목을 입력해주세요.")
        return

    # 인원 숫자 확인
    try:
        people = int(people)
        budget = int(budget.replace(",", ""))

    except ValueError:
        messagebox.showwarning("입력 오류", "인원과 예산은 숫자로 입력해주세요.")
        return

    # 입력값 확인
    if people <= 0 or budget <= 0:
        messagebox.showwarning("입력 오류", "인원과 예산은 0보다 커야 합니다.")
        return

    # 선택한 테마 표시
    theme_text = ", ".join(themes) if themes else "선택 안 함"

    # 입력 정보 확인
    messagebox.showinfo(
        "여행 정보 확인",
        f"여행 국가: {country}\n"
        f"여행 지역: {region}\n"
        f"여행 기간: {start_date} ~ {end_date}\n"
        f"여행 인원: {people}명\n"
        f"총 예산: {budget:,}원\n"
        f"여행 테마: {theme_text}"
    )


# 일정 생성 버튼
create_button = Button(
    window,
    text="여행 일정 생성",
    font=("맑은 고딕", 12, "bold"),
    bg="blue",
    fg="white",
    width=20,
    height=2,
    command=create_schedule
)
create_button.pack(pady=10)

window.mainloop()