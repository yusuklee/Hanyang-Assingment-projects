const hotels = [
  ["서울", "프랑소와펫 서래점", "https://www.instagram.com/francoispet_official?igsh=MWZjeWFqZmMwb3kzYQ=="],
  ["서울", "펫대손손 애견유치원&호텔", "https://www.instagram.com/petdaesonson?igsh=MTl3cjMwdXI2cjMybA=="],
  ["서울", "펫대손손 애견센터 신대방점", "https://www.instagram.com/petdaesonson_01?igsh=YzB2amxwb2sydDM5"],
  ["서울", "펫대손손 애견센터 가산점", "https://www.instagram.com/petdaesonson_02?igsh=cWNudW16Mm1wNzll"],
  ["서울", "펫솔루션 애견미용 애견호텔 애견유치원", "https://www.instagram.com/petsolution_._?igsh=MXMzZzVobTloM3Fneg=="],
  ["서울", "펫빌리지 애견유치원&애견호텔", "https://www.instagram.com/petvillage_pvlg?igsh=MWl5ejc1cDlsaWx5ZA=="],
  ["서울", "꼬마네펫데이케어센터", "https://www.instagram.com/kkomane_daycare?igsh=MW4waHkxa2N6aXZleQ=="],
  ["서울", "도그비잉펫케어2호점", "https://www.instagram.com/dogbeing_petcare_ks?igsh=ODFxZmpjczZhY2R2"],
  ["서울", "멍그니엘 은평점", "https://www.instagram.com/munggniel_eunpyeong?igsh=MXdydnNuaW9xY3l5Mw=="],
  ["서울", "핑키펫 애견유치원&애견호텔", "https://www.instagram.com/pinkypet_hotel?igsh=dDd5cnMyajhtc2J6"],
  ["서울", "아이조아펫파크 서울점", "https://www.instagram.com/ijoaitaewon?igsh=MWZ1OG15Zzc5dmVocQ=="],
  ["서울", "놀러오개 애견유치원 애견호텔 서대문점", "https://www.instagram.com/noleoogae_sdm?igsh=M2VrMmQzNDM5MWcx"],
  ["서울", "놀러오개 동대문점", "https://www.instagram.com/noleoogae_ddm?igsh=MXdrZWNhbmpjeXAxeA=="],
  ["서울", "가히애견 광진건대점", "https://www.instagram.com/gahi_dog2?igsh=dTY3dXVodmltcnlp"],
  ["서울", "편안하개 애견호텔", "https://www.instagram.com/pyeonan_doghotel?igsh=MXR3YTFodXA5YTYwZg=="],
  ["서울", "호텔 독스 애견호텔&유치원", "https://www.instagram.com/hotel_dogs_yongsan?igsh=Z3E0OXdkdHBmMmhk"],
  ["서울", "루프독 애견유치원 애견호텔", "https://www.instagram.com/roofdog1027?igsh=MWd1aDNiejVyMHU1eg=="],
  ["경기", "펫드림 애견유치원호텔", "https://www.instagram.com/petdream_kindergarten?igsh=bXJjbnBramtsbnZu"],
  ["경기", "더 펫 라운지", "https://www.instagram.com/thepet_lounge_?igsh=MWs3dW8yNDNqcWVqaw=="],
  ["경기", "프랑소와펫 판교점", "https://www.instagram.com/francoispet_pangyo?igsh=MWlpNW44d2diaDdkZw=="],
  ["경기", "프랑소와펫 삼송점", "https://www.instagram.com/francoispet_samsong?igsh=cDJvdmlkMmc5b3Rx"],
  ["경기", "탑클래스펫 판교점", "https://www.instagram.com/topclasspet.pangyo?igsh=cmR5a2pjaW96bHN2"],
  ["경기", "펫라운지 애견유치원 애견호텔 애견미용 안양", "https://www.instagram.com/anyang_petlounge?igsh=MXZqYmdmbGtmbnd0OQ=="],
  ["경기", "펫라운지 군포", "https://www.instagram.com/gunpo_petlounge?igsh=eW13bmVsbXlhZXMy"],
  ["경기", "펫라운지 부천", "https://www.instagram.com/bucheon_petlounge?igsh=MW8wMjVxODgxcmthdA=="],
  ["경기", "펫라운지 수원", "https://www.instagram.com/suwon_petlounge?igsh=MTBsaGUzOHZ0ZGJydg=="],
  ["경기", "런투독 펫유치원&호텔", "https://www.instagram.com/runtodog?igsh=MWZqNnI4MWt6cXpxOA=="],
  ["경기", "도그비잉펫케어", "https://www.instagram.com/dogbeingkorea?igsh=MThybWRtazBkdGR1NA=="],
  ["경기", "위드펫홈 애견호텔", "https://www.instagram.com/with_pet_home_?igsh=MXhzZHo4ODB5OGh6cg=="],
  ["경기", "공항 가까운 전원주택 펫시터", "https://www.instagram.com/garden_pet_sitter?igsh=M2VkZXhudXQ3c2c4"],
  ["경기", "펫인쥬 애견유치원&애견호텔", "https://www.instagram.com/petinzoo_kinderhotel_?igsh=MWM0M2d5YnZhNDg4dw=="],
  ["경기", "의정부애견호텔SM펫살롱", "https://www.instagram.com/sm_petsalon?igsh=MWdma3UzdTRoZ3N2Mg=="],
  ["경기", "마루펫케어", "https://www.instagram.com/maru.pocheon.pet?igsh=MXVqdndtMDVoeXc0Zw=="],
  ["경기", "블루펫", "https://www.instagram.com/blue_pet_cc?igsh=dWhvdXQyOGl4OHZu"],
  ["경기", "펫플러스라이프 애견미용호텔유치원 24시간돌봄센타", "https://www.instagram.com/petpluslife2020?igsh=MXgxandnbHl3czczcQ=="],
  ["경기", "휘게펫케어 수원영통점", "https://www.instagram.com/hygge_petcare?igsh=MTIwNjc5ajZ6YTN0Nw=="],
  ["경기", "펫 필드 호텔", "https://www.instagram.com/rkddkwl02018?igsh=ZnRpb3N3eXRxamVt"],
  ["경기", "이웃집멍 애견유치원&애견호텔", "https://www.instagram.com/nextdoor_meong?igsh=MmM2dDBlODYzcnZp"],
  ["경기", "놀러오개 애견유치원 애견호텔 기흥점", "https://www.instagram.com/noleoogae_giheung?igsh=c2xiOWwzM2E0NmJm"],
  ["경기", "놀러오개 화성병점진안점", "https://www.instagram.com/noleoogae_jinan?igsh=MXZvY3diODRzaWFnag=="],
  ["경기", "놀러오개 동산점", "https://www.instagram.com/noleoogae_dongsan?igsh=MWcxOGo0M2ZuYnh2bg=="],
  ["경기", "놀러오개 수원금곡점", "https://www.instagram.com/noleoogae_geumgok?igsh=eGhxYmJjM2g2NGs4"],
  ["경기", "놀러오개 수원세류점", "https://www.instagram.com/noleoogae_suwon?igsh=Z21mc253ajB3eHF4"],
  ["인천", "호텔펫코리아", "https://www.instagram.com/hotelpetkorea?igsh=dDhxZ28waHB2djNv"],
  ["인천", "커뮤니캣 고양이 호텔&미용실", "https://www.instagram.com/hee_jin_pet_style09?igsh=MWZ2NDkxaGhvMG5tZg=="],
  ["인천", "멍냥이펫싸롱,펫호텔 애견미용.애견호텔", "https://www.instagram.com/mn2petsalon_pet_hotel?igsh=bzF6aW40cWZjaHdm"],
  ["인천", "더위크앤리조트 더우프앤 펫호텔", "https://www.instagram.com/thewoof_and?igsh=MTVnMGFxZWZia2Y3Yw=="],
  ["인천", "루나펫", "https://www.instagram.com/luna__hotel?igsh=MXRtdnlrdWdreWJocw=="],
  ["인천", "놀러오개 애견유치원 애견호텔 청라신도시점", "https://www.instagram.com/noleoogae_cheongna?igsh=b254NmpzYTFsM3I2"],
  ["인천", "놀러오개 도화점", "https://www.instagram.com/noleoogae_dohwa?igsh=Y2FocGxkZjdidHk1"]
].map(([region, name, instagram], index) => {
  const id = index + 1;
  const hasKindergarten = /유치원|데이케어|센터|파크|라운지|케어/.test(name);
  const hasCat = /고양이|캣|냥/.test(name);
  const is24 = /24시간|공항|전원주택/.test(name);
  const nightly = 45000 + (index % 9) * 7000;
  const rating = (4.72 + (index % 18) / 100).toFixed(2);
  return {
    id,
    region,
    name,
    instagram,
    rating,
    nightly,
    image: `assets/pet-hotel-${String((index % 12) + 1).padStart(2, "0")}.jpg?v=pet3`,
    features: [
      hasKindergarten ? "애견유치원 운영" : "안정적인 개별 호텔링",
      hasCat ? "고양이 케어 가능" : "소형견부터 중형견까지 상담",
      is24 ? "24시간 돌봄 문의 가능" : "인스타그램 상담 연결",
      "위생 관리와 놀이 시간을 함께 제공"
    ],
    tags: [
      hasKindergarten ? "유치원" : "호텔",
      hasCat ? "고양이" : "강아지",
      is24 ? "24시간" : "상담 가능"
    ],
    distance: `${1 + (index % 8)}.${index % 10}km`,
    district: region === "서울" ? ["서초", "금천", "용산", "은평", "광진", "동대문"][index % 6] : region === "경기" ? ["성남", "고양", "수원", "부천", "안양", "용인"][index % 6] : ["중구", "청라", "도화", "송도"][index % 4]
  };
});

const grid = document.getElementById("hotelGrid");
const resultCount = document.getElementById("resultCount");
const pageTitle = document.getElementById("pageTitle");
const regionSearch = document.getElementById("regionSearch");
const detailView = document.getElementById("detailView");
const detailContent = document.getElementById("detailContent");
const serviceModal = document.getElementById("serviceModal");
let activeRegion = "서울";
let activeFeature = "";

function currency(value) {
  return value.toLocaleString("ko-KR");
}

function renderCards() {
  const keyword = regionSearch.value.trim();
  const list = hotels.filter((hotel) => {
    const regionMatch = activeRegion === "all" || hotel.region === activeRegion;
    const featureMatch = !activeFeature || hotel.features.join(" ").includes(activeFeature) || hotel.tags.includes(activeFeature);
    const keywordMatch = !keyword || `${hotel.region} ${hotel.name} ${hotel.district}`.includes(keyword);
    return regionMatch && featureMatch && keywordMatch;
  });

  const titleRegion = activeRegion === "all" ? "수도권" : activeRegion;
  pageTitle.textContent = `${titleRegion}의 인기 펫숙소`;
  resultCount.textContent = `${list.length}개 숙소`;

  grid.innerHTML = list.map((hotel) => `
    <button class="hotel-card" type="button" data-id="${hotel.id}">
      <span class="photo-wrap">
        <img src="${hotel.image}" alt="${hotel.name} 숙소 사진" loading="lazy" />
        <span class="badge">${hotel.region} ${hotel.district}</span>
        <span class="favorite" aria-hidden="true">♡</span>
      </span>
      <span class="card-title-row">
        <span class="hotel-name">${hotel.name}</span>
        <span class="rating">★ ${hotel.rating}</span>
      </span>
      <span class="meta">${hotel.tags.join(" · ")} · 반경 ${hotel.distance}</span>
      <span class="price"><strong>₩${currency(hotel.nightly)}</strong> / 박</span>
    </button>
  `).join("");
}

function renderDetail(id) {
  const hotel = hotels.find((item) => item.id === Number(id));
  if (!hotel) return;

  detailContent.innerHTML = `
    <div class="detail-body">
      <div class="detail-title-row">
        <div>
          <h2 id="detailTitle">${hotel.name}</h2>
          <p class="detail-sub">${hotel.region} ${hotel.district} · ★ ${hotel.rating} · ${hotel.tags.join(" · ")}</p>
        </div>
        <a class="insta-button" href="${hotel.instagram}" target="_blank" rel="noreferrer">인스타그램 보기</a>
      </div>

      <div class="detail-gallery">
        <div class="detail-main-photo"><img src="${hotel.image}" alt="${hotel.name} 공식 대표 이미지" /></div>
        <div class="official-photo-note">
          <p class="eyebrow">참고 이미지</p>
          <h3>펫호텔 분위기를 보여주는 공통 참고 사진입니다.</h3>
          <p>이 사진은 해당 업체의 실제 시설 사진이 아니라, PAW SURE 데모 화면용 펫호텔 참고 이미지입니다. 실제 시설은 업체 공식 채널에서 확인해주세요.</p>
          <a class="insta-button" href="${hotel.instagram}" target="_blank" rel="noreferrer">업체 정보 확인</a>
        </div>
      </div>

      <div class="detail-layout">
        <section class="detail-copy">
          <h3>${hotel.region}에서 안심하고 맡기는 펫호텔</h3>
          <ul class="feature-list">
            ${hotel.features.map((feature) => `<li><strong>${feature}</strong><br><span class="meta">예약 전 인스타그램으로 운영 시간, 객실 타입, 케어 방식을 확인해보세요.</span></li>`).join("")}
          </ul>
          <p class="description">
            PAW SURE는 보호자가 숙소 분위기와 상담 채널을 빠르게 비교할 수 있도록 만든 펫호텔 중개 화면입니다.
            실제 예약 전에는 예방접종 조건, 중성화 여부, 분리불안 케어, 야간 상주 여부, 픽업 가능 지역을 업체에 직접 확인하는 흐름을 권장합니다.
          </p>
        </section>

        <aside class="booking-box">
          <h3>₩${currency(hotel.nightly)} <span class="meta">/ 박</span></h3>
          <p class="price-line meta">★ ${hotel.rating} · 후기 준비중</p>
          <div class="booking-fields">
            <label>체크인<input type="date" value="2026-06-05"></label>
            <label>체크아웃<input type="date" value="2026-06-07"></label>
            <label>반려동물<select><option>강아지 1마리</option><option>강아지 2마리</option><option>고양이 1마리</option></select></label>
            <label>케어타입<select><option>호텔링</option><option>유치원+호텔</option><option>미용+호텔</option></select></label>
          </div>
          <a class="reserve-button" href="${hotel.instagram}" target="_blank" rel="noreferrer">상담 요청</a>
          <div class="fee-lines">
            <div><span>2박 예상 요금</span><span>₩${currency(hotel.nightly * 2)}</span></div>
            <div><span>PAW SURE 수수료</span><span>₩0</span></div>
            <div class="total"><span>총 예상 금액</span><span>₩${currency(hotel.nightly * 2)}</span></div>
          </div>
        </aside>
      </div>
    </div>
  `;

  detailView.classList.add("open");
  detailView.setAttribute("aria-hidden", "false");
  document.body.style.overflow = "hidden";
}

function closeDetail() {
  detailView.classList.remove("open");
  detailView.setAttribute("aria-hidden", "true");
  document.body.style.overflow = "";
}

function openServiceModal() {
  serviceModal.classList.add("open");
  serviceModal.setAttribute("aria-hidden", "false");
  document.body.style.overflow = "hidden";
}

function closeServiceModal() {
  serviceModal.classList.remove("open");
  serviceModal.setAttribute("aria-hidden", "true");
  document.body.style.overflow = "";
}

document.querySelectorAll(".category").forEach((button) => {
  button.addEventListener("click", () => {
    document.querySelectorAll(".category").forEach((item) => item.classList.remove("active"));
    button.classList.add("active");
    activeRegion = button.dataset.region || "all";
    activeFeature = button.dataset.feature || "";
    renderCards();
  });
});

document.getElementById("searchButton").addEventListener("click", renderCards);
regionSearch.addEventListener("input", renderCards);

document.querySelectorAll("[data-service]").forEach((button) => {
  button.addEventListener("click", openServiceModal);
});

grid.addEventListener("click", (event) => {
  const card = event.target.closest(".hotel-card");
  if (card) {
    const params = new URLSearchParams({
      check_in: "2026-06-05",
      check_out: "2026-06-07",
      previous_page_section_name: "petsure_home"
    });
    window.location.href = `/rooms/${card.dataset.id}?${params.toString()}`;
  }
});

detailView.addEventListener("click", (event) => {
  if (event.target.matches("[data-close-detail]")) closeDetail();
});

serviceModal.addEventListener("click", (event) => {
  if (event.target.matches("[data-close-service]")) closeServiceModal();
});

document.addEventListener("keydown", (event) => {
  if (event.key === "Escape") {
    closeDetail();
    closeServiceModal();
  }
});

renderCards();
