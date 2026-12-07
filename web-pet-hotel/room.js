const roomRoot = document.getElementById("roomRoot");
const serviceModal = document.getElementById("serviceModal");

function currency(value) {
  return value.toLocaleString("ko-KR");
}

function roomIdFromPath() {
  const match = window.location.pathname.match(/\/rooms\/(\d+)/);
  return match ? match[1] : "1";
}

function dateValue(name, fallback) {
  return new URLSearchParams(window.location.search).get(name) || fallback;
}

async function loadRoom() {
  const id = roomIdFromPath();
  const [hotelResponse, reviewResponse] = await Promise.all([
    fetch(`/api/hotels/${id}`),
    fetch(`/api/hotels/${id}/reviews`)
  ]);

  if (!hotelResponse.ok) {
    roomRoot.innerHTML = `<section class="room-loading">숙소를 찾을 수 없습니다.</section>`;
    return;
  }

  const hotel = await hotelResponse.json();
  const reviews = await reviewResponse.json();
  renderRoom(hotel, reviews);
}

function renderRoom(hotel, reviews) {
  const checkIn = dateValue("check_in", "2026-06-05");
  const checkOut = dateValue("check_out", "2026-06-07");
  const displayRating = "5.0";
  const optionItems = [
    "청결한 개별룸",
    "상담 후 체크인",
    "사진 알림 문의 가능",
    "급식 및 투약 상담",
    "실내 케어",
    "TV/모니터링 문의"
  ];
  const introLines = hotel.descriptionSections[0].body.filter(Boolean).slice(0, 6);

  roomRoot.innerHTML = `
    <section class="room-hero">
      <div class="room-title-row">
        <div>
          <h1>${hotel.name}</h1>
          <p class="detail-sub">${hotel.region} ${hotel.district}의 펫호텔</p>
        </div>
        <a class="insta-button" href="${hotel.instagram}" target="_blank" rel="noreferrer">업체 정보 보기</a>
      </div>

      <div id="photos" class="room-photo-layout">
        <img class="room-main-image" src="/${hotel.images[0]}" alt="${hotel.name} 펫호텔 사진 1" />
        <div class="room-thumb-grid">
          ${hotel.images.slice(1).map((image, index) => `
            <img src="/${image}" alt="${hotel.name} 펫호텔 사진 ${index + 2}" />
          `).join("")}
        </div>
      </div>
    </section>

    <section class="room-content">
      <div class="room-main">
        <section class="room-section host-summary">
          <h2>${hotel.region}의 펫호텔 객실</h2>
          <div class="stay-facts">
            ${hotel.stayFacts.map((fact) => `<span>${fact}</span>`).join("")}
          </div>
          <p class="room-rating-line">★ ${displayRating} · <a href="#reviews">후기 ${reviews.length}개</a></p>
        </section>

        <section class="guest-favorite-card" aria-label="게스트 선호 요약">
          <div class="favorite-label">
            <span class="laurel left"></span>
            <strong>게스트<br>선호</strong>
            <span class="laurel right"></span>
          </div>
          <p>PAW SURE 보호자에게 가장 사랑받는 펫호텔 중 하나입니다.</p>
          <div class="favorite-score">
            <strong>${displayRating}</strong>
            <span>★★★★★</span>
          </div>
          <div class="favorite-score">
            <strong>${reviews.length}개</strong>
            <span>후기</span>
          </div>
        </section>

        <section class="room-section option-summary">
          ${optionItems.map((item) => `<div><span class="option-icon">▣</span>${item}</div>`).join("")}
        </section>

        <section class="host-card">
          <div class="host-avatar">P</div>
          <div>
            <strong>호스트: ${hotel.name}</strong>
            <p>펫호텔 · 상담 연결 가능</p>
          </div>
        </section>

        <div class="translation-note">일부 정보는 업체별 상담 내용에 따라 달라질 수 있습니다.</div>

        <section class="room-section description-section compact-description">
          <h2>숙소 설명</h2>
          ${introLines.map((line) => `<p>${line}</p>`).join("")}
          <button class="more-button" type="button" id="descriptionMoreButton">더 보기</button>
        </section>

        <section id="location" class="room-section">
          <h2>숙박장소 위치</h2>
          <p class="detail-sub">${hotel.address}</p>
          <iframe
            class="map-frame"
            title="${hotel.name} 지도"
            src="https://www.openstreetmap.org/export/embed.html?bbox=${hotel.map.bbox}&layer=mapnik&marker=${hotel.map.lat},${hotel.map.lng}">
          </iframe>
          <a class="map-link" href="https://www.openstreetmap.org/search?query=${encodeURIComponent(hotel.address)}" target="_blank" rel="noreferrer">큰 지도에서 보기</a>
        </section>

        <section id="reviews" class="room-section review-section">
          <h2>★ ${displayRating} · 후기 ${reviews.length}개</h2>
          <a class="review-policy" href="#">후기 운영 방식</a>
          <div class="review-score-row">
            <div class="overall-score">
              <strong>전체 평점</strong>
              <div class="score-bars">
                <span>5 <b></b></span>
                <span>4 <b></b></span>
                <span>3 <b></b></span>
                <span>2 <b></b></span>
                <span>1 <b></b></span>
              </div>
            </div>
            ${[
              ["청결도", "5.0", "sparkle"],
              ["정확도", "5.0", "check"],
              ["체크인", "5.0", "key"],
              ["의사소통", "5.0", "chat"],
              ["위치", "5.0", "map"],
              ["가격 대비 만족도", "5.0", "tag"]
            ].map((item) => `
              <div class="score-category icon-${item[2]}">
                <strong>${item[0]}</strong>
                <span>${item[1]}</span>
                <em aria-hidden="true"></em>
              </div>
            `).join("")}
          </div>
          <div class="review-grid">
            ${reviews.map((review) => `
              <article class="review-card">
                <div class="review-author">
                  <span class="review-avatar">${review.author.slice(0, 1)}</span>
                  <div><strong>${review.author}</strong><small>PAW SURE 이용자</small></div>
                </div>
                <span>★★★★★ · ${review.date}</span>
                <p>${review.content}</p>
                <button type="button" class="review-more">더 보기</button>
              </article>
            `).join("")}
          </div>
        </section>

        <section id="amenities" class="room-section amenity-section">
          <h2>숙소 편의시설</h2>
          <div class="amenity-list">
            ${[
              "개별 휴식룸",
              "실내 놀이 공간",
              "급식 관리",
              "사진 알림 문의",
              "상담 후 체크인",
              "체급별 케어 문의",
              "응급 연락망 확인",
              "고양이 케어 문의"
            ].map((item) => `<div><span class="option-icon">▣</span>${item}</div>`).join("")}
          </div>
          <button class="more-button" type="button">편의시설 8개 모두 보기</button>
        </section>
      </div>

      <aside class="booking-box room-booking">
        <p class="deal-note">이 요금은 최근 조회 기준입니다</p>
        <h3>총액 <span class="old-price">₩${currency(Math.round(hotel.nightly * 2 * 1.38))}</span> ₩${currency(hotel.nightly * 2)}</h3>
        <div class="booking-fields">
          <label>체크인<input id="bookCheckIn" type="date" value="${checkIn}"></label>
          <label>체크아웃<input id="bookCheckOut" type="date" value="${checkOut}"></label>
          <div class="full-field pet-guest-field">
            <button type="button" id="petGuestToggle" class="pet-guest-toggle">
              <span>반려동물</span>
              <strong id="petGuestSummary">강아지 1마리</strong>
              <span class="chevron">⌃</span>
            </button>
            <div id="petGuestPanel" class="pet-guest-panel" hidden>
              <div class="guest-counter">
                <div><strong>성견</strong><span>13개월 이상</span></div>
                <div class="counter-actions"><button type="button" data-count="adult" data-delta="-1">−</button><span id="adultCount">1</span><button type="button" data-count="adult" data-delta="1">+</button></div>
              </div>
              <div class="guest-counter">
                <div><strong>어린견</strong><span>2~12개월</span></div>
                <div class="counter-actions"><button type="button" data-count="puppy" data-delta="-1">−</button><span id="puppyCount">0</span><button type="button" data-count="puppy" data-delta="1">+</button></div>
              </div>
              <div class="guest-counter">
                <div><strong>고양이</strong><span>별도 상담</span></div>
                <div class="counter-actions"><button type="button" data-count="cat" data-delta="-1">−</button><span id="catCount">0</span><button type="button" data-count="cat" data-delta="1">+</button></div>
              </div>
              <div class="guest-counter">
                <div><strong>반려동물</strong><span>보조동물 동반하시나요?</span></div>
                <div class="counter-actions"><button type="button" data-count="support" data-delta="-1">−</button><span id="supportCount">0</span><button type="button" data-count="support" data-delta="1">+</button></div>
              </div>
              <p>업체별 최대 수용 마릿수는 상담 후 확정됩니다.</p>
              <button type="button" id="petGuestClose">닫기</button>
            </div>
          </div>
          <div class="full-field care-type-field">
            <button type="button" id="careTypeToggle" class="pet-guest-toggle">
              <span>케어타입</span>
              <strong id="careTypeSummary">호텔링</strong>
              <span class="chevron">⌃</span>
            </button>
            <div id="careTypePanel" class="care-type-panel" hidden>
              <button type="button" data-care="호텔링">
                <strong>호텔링</strong>
                <span>1박 이상 머무는 기본 펫호텔 케어</span>
              </button>
              <button type="button" data-care="유치원+호텔">
                <strong>유치원+호텔</strong>
                <span>낮 시간 놀이와 사회성 케어를 함께 상담</span>
              </button>
              <button type="button" data-care="미용+호텔">
                <strong>미용+호텔</strong>
                <span>호텔링 전후 미용 가능 여부 문의</span>
              </button>
              <button type="button" id="careTypeClose">닫기</button>
            </div>
          </div>
          <div class="full-field care-type-field insurance-field">
            <button type="button" id="insuranceToggle" class="pet-guest-toggle">
              <span>보험</span>
              <strong id="insuranceSummary">기본형</strong>
              <span class="chevron">⌃</span>
            </button>
            <div id="insurancePanel" class="care-type-panel" hidden>
              <button type="button" data-insurance="기본형">
                <strong>기본형</strong>
                <span>상해·질병 등 기본 보장 포함 · 추가금액 없음</span>
              </button>
              <button type="button" data-insurance="PLUS형 (₩3,000/일)">
                <strong>PLUS형 <small>₩3,000 (일)</small></strong>
                <span>기본형 + 배상책임 · 수술비 · 입원비 · 통원비 보장 추가</span>
              </button>
              <button type="button" id="insuranceClose">닫기</button>
            </div>
          </div>
        </div>
        <button class="reserve-button" type="button" id="bookingButton">예약하기</button>
        <div id="bookingResult" class="booking-result" aria-live="polite"></div>
        <p class="booking-help">예약 확정 전에는 요금이 청구되지 않습니다.</p>
      </aside>
    </section>

    <section id="descriptionModal" class="description-modal" aria-hidden="true">
      <div class="description-backdrop" data-close-description></div>
      <article class="description-box" role="dialog" aria-modal="true" aria-labelledby="descriptionModalTitle">
        <button class="description-close" type="button" data-close-description aria-label="숙소 설명 닫기">x</button>
        <h2 id="descriptionModalTitle">숙소 설명</h2>
        ${hotel.descriptionSections.map((section) => `
          <section class="modal-description-section">
            <h3>${section.title}</h3>
            ${section.body.map((line) => line ? `<p>${line}</p>` : `<br>`).join("")}
          </section>
        `).join("")}
      </article>
    </section>
  `;

  document.getElementById("bookingButton").addEventListener("click", () => createBooking(hotel.id));
  document.getElementById("descriptionMoreButton").addEventListener("click", openDescriptionModal);
  setupPetGuestPanel();
  setupCareTypePanel();
  setupInsurancePanel();
}

function openDescriptionModal() {
  const modal = document.getElementById("descriptionModal");
  modal.classList.add("open");
  modal.setAttribute("aria-hidden", "false");
  document.body.style.overflow = "hidden";
}

function closeDescriptionModal() {
  const modal = document.getElementById("descriptionModal");
  if (!modal) return;
  modal.classList.remove("open");
  modal.setAttribute("aria-hidden", "true");
  document.body.style.overflow = "";
}

function setupPetGuestPanel() {
  const state = { adult: 1, puppy: 0, cat: 0, support: 0 };
  const panel = document.getElementById("petGuestPanel");
  const toggle = document.getElementById("petGuestToggle");
  const summary = document.getElementById("petGuestSummary");

  function label() {
    const parts = [];
    if (state.adult) parts.push(`강아지 ${state.adult}마리`);
    if (state.puppy) parts.push(`어린견 ${state.puppy}마리`);
    if (state.cat) parts.push(`고양이 ${state.cat}마리`);
    if (state.support) parts.push(`보조동물 ${state.support}마리`);
    return parts.join(", ") || "반려동물 없음";
  }

  function render() {
    document.getElementById("adultCount").textContent = state.adult;
    document.getElementById("puppyCount").textContent = state.puppy;
    document.getElementById("catCount").textContent = state.cat;
    document.getElementById("supportCount").textContent = state.support;
    summary.textContent = label();
  }

  toggle.addEventListener("click", () => {
    panel.hidden = !panel.hidden;
    toggle.classList.toggle("open", !panel.hidden);
  });

  document.querySelectorAll("[data-count]").forEach((button) => {
    button.addEventListener("click", () => {
      const key = button.dataset.count;
      const delta = Number(button.dataset.delta);
      state[key] = Math.max(0, state[key] + delta);
      render();
    });
  });

  document.getElementById("petGuestClose").addEventListener("click", () => {
    panel.hidden = true;
    toggle.classList.remove("open");
  });

  render();
}

function setupCareTypePanel() {
  const panel = document.getElementById("careTypePanel");
  const toggle = document.getElementById("careTypeToggle");
  const summary = document.getElementById("careTypeSummary");

  toggle.addEventListener("click", () => {
    panel.hidden = !panel.hidden;
    toggle.classList.toggle("open", !panel.hidden);
  });

  document.querySelectorAll("[data-care]").forEach((button) => {
    button.addEventListener("click", () => {
      summary.textContent = button.dataset.care;
      panel.hidden = true;
      toggle.classList.remove("open");
    });
  });

  document.getElementById("careTypeClose").addEventListener("click", () => {
    panel.hidden = true;
    toggle.classList.remove("open");
  });
}

function setupInsurancePanel() {
  const panel = document.getElementById("insurancePanel");
  const toggle = document.getElementById("insuranceToggle");
  const summary = document.getElementById("insuranceSummary");

  toggle.addEventListener("click", () => {
    panel.hidden = !panel.hidden;
    toggle.classList.toggle("open", !panel.hidden);
  });

  document.querySelectorAll("[data-insurance]").forEach((button) => {
    button.addEventListener("click", () => {
      summary.textContent = button.dataset.insurance;
      panel.hidden = true;
      toggle.classList.remove("open");
    });
  });

  document.getElementById("insuranceClose").addEventListener("click", () => {
    panel.hidden = true;
    toggle.classList.remove("open");
  });
}

async function createBooking(hotelId) {
  const payload = {
    hotelId,
    checkIn: document.getElementById("bookCheckIn").value,
    checkOut: document.getElementById("bookCheckOut").value,
    pet: document.getElementById("petGuestSummary").textContent,
    care: document.getElementById("careTypeSummary").textContent,
    insurance: document.getElementById("insuranceSummary").textContent
  };

  const response = await fetch("/api/bookings", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload)
  });
  const result = await response.json();
  document.getElementById("bookingResult").textContent = result.message;
}

function openServiceModal() {
  serviceModal.classList.add("open");
  serviceModal.setAttribute("aria-hidden", "false");
}

function closeServiceModal() {
  serviceModal.classList.remove("open");
  serviceModal.setAttribute("aria-hidden", "true");
}

document.querySelectorAll("[data-service]").forEach((button) => {
  button.addEventListener("click", openServiceModal);
});

serviceModal.addEventListener("click", (event) => {
  if (event.target.matches("[data-close-service]")) closeServiceModal();
});

document.addEventListener("keydown", (event) => {
  if (event.key === "Escape") {
    closeServiceModal();
    closeDescriptionModal();
  }
});

document.addEventListener("click", (event) => {
  if (event.target.matches("[data-close-description]")) closeDescriptionModal();
});

loadRoom().catch(() => {
  roomRoot.innerHTML = `<section class="room-loading">숙소 정보를 불러오지 못했습니다. 서버를 확인해주세요.</section>`;
});
