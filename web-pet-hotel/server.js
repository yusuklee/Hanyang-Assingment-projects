const http = require("http");
const crypto = require("crypto");
const fs = require("fs");
const path = require("path");

const ROOT = __dirname;
const PORT = process.env.PORT || 3000;
const BOOKINGS_FILE = path.join(ROOT, "data", "bookings.json");
const USERS_FILE = path.join(ROOT, "data", "users.json");
const sessions = new Map();

const mimeTypes = {
  ".html": "text/html; charset=utf-8",
  ".css": "text/css; charset=utf-8",
  ".js": "application/javascript; charset=utf-8",
  ".json": "application/json; charset=utf-8",
  ".jpg": "image/jpeg",
  ".jpeg": "image/jpeg",
  ".png": "image/png",
  ".svg": "image/svg+xml"
};

function sourceRows() {
  const app = fs.readFileSync(path.join(ROOT, "app.js"), "utf8");
  const rows = [];
  const pattern = /\["([^"]+)",\s*"([^"]+)",\s*"([^"]+)"\]/g;
  let match;
  while ((match = pattern.exec(app))) {
    rows.push({ region: match[1], name: match[2], instagram: match[3] });
  }
  return rows;
}

const districts = {
  "서울": ["서초", "금천", "용산", "은평", "광진", "동대문"],
  "경기": ["성남", "고양", "수원", "부천", "안양", "용인"],
  "인천": ["중구", "청라", "도화", "송도"]
};

const knownAddresses = {
  1: "서울 서초구 서래로1길 18 엠제이빌딩 1층, 지하1층"
};

const coords = {
  "서울": { lat: 37.5665, lng: 126.9780 },
  "경기": { lat: 37.4138, lng: 127.5183 },
  "인천": { lat: 37.4563, lng: 126.7052 }
};

function bbox(lat, lng) {
  return [lng - 0.018, lat - 0.012, lng + 0.018, lat + 0.012].map((n) => n.toFixed(5)).join("%2C");
}

function buildHotels() {
  return sourceRows().map((row, index) => {
    const id = index + 1;
    const districtList = districts[row.region] || ["중심"];
    const district = districtList[index % districtList.length];
    const hasKindergarten = /유치원|데이케어|센터|파크|라운지|케어/.test(row.name);
    const hasCat = /고양이|캣|냥/.test(row.name);
    const is24 = /24시간|공항|전원주택/.test(row.name);
    const base = coords[row.region] || coords["서울"];
    const lat = +(base.lat + ((index % 9) - 4) * 0.008).toFixed(6);
    const lng = +(base.lng + ((index % 7) - 3) * 0.01).toFixed(6);
    return {
      id,
      region: row.region,
      district,
      name: row.name,
      instagram: row.instagram,
      rating: +(4.72 + (index % 18) / 100).toFixed(2),
      nightly: 45000 + (index % 9) * 7000,
      image: `assets/pet-hotel-${String((index % 12) + 1).padStart(2, "0")}.jpg?v=pet3`,
      images: [0, 1, 2, 3, 4].map((step) => (
        `assets/pet-hotel-${String(((index + step) % 12) + 1).padStart(2, "0")}.jpg?v=pet3`
      )),
      address: knownAddresses[id] || `${row.region} ${district} 일대`,
      map: { lat, lng, bbox: bbox(lat, lng) },
      hostLine: `${district} 근처 펫호텔 · ${hasKindergarten ? "유치원 병행" : "호텔링 중심"}`,
      stayFacts: [
        "최대 반려견 1마리",
        "개별 휴식룸 1개",
        "전용 급식 공간 1개",
        "상담 후 체크인"
      ],
      highlights: [
        {
          title: `${district} 근처`,
          text: "방문 전 위치와 이동 동선을 확인하기 좋은 펫호텔입니다."
        },
        {
          title: "체크인 상담 가능",
          text: "반려견 성향, 식사 시간, 투약 여부를 맡기기 전에 미리 조율할 수 있습니다."
        },
        {
          title: "케어 사진 문의 가능",
          text: "호텔링 중 사진 알림과 상태 공유 가능 여부를 업체 공식 채널에서 확인할 수 있습니다."
        },
        {
          title: "개별 급식 관리",
          text: "사료, 간식, 약 복용 일정이 있다면 예약 전 전달할 수 있습니다."
        }
      ],
      features: [
        hasKindergarten ? "애견유치원 운영" : "안정적인 개별 호텔링",
        hasCat ? "고양이 케어 가능" : "소형견부터 중형견까지 상담",
        is24 ? "24시간 돌봄 문의 가능" : "인스타그램 상담 연결",
        "위생 관리와 놀이 시간을 함께 제공"
      ],
      amenities: ["실내 케어", "상담 예약", "사진 알림 문의", "위치 확인", "개별 급식 상담", "준비물 안내", "체급별 케어 문의", "응급 연락망 확인"],
      descriptionSections: [
        {
          title: "숙소 설명",
          body: [
            `*${district} 근처에서 반려견을 맡기기 좋은 펫호텔`,
            "",
            `${row.name}은 보호자가 외출, 출장, 여행 중 반려견을 맡길 수 있도록 호텔링 상담을 연결하는 PAW SURE 추천 숙소입니다.`,
            "방문 전 반려견의 성향, 체급, 식사 습관, 사회성, 분리불안 여부를 업체와 미리 상담해보세요.",
            "",
            "반려견이 낯선 공간에서도 편하게 쉴 수 있도록 개별 휴식 공간, 실내 케어, 놀이 시간 여부를 확인하는 것을 추천합니다."
          ]
        },
        {
          title: "숙소",
          body: [
            "안녕하세요.",
            "작지만 깔끔하고 안정적인 호텔링을 찾는 보호자를 위한 펫호텔 안내 페이지입니다.",
            "",
            "기본적으로 1마리 기준 상담을 권장하며, 2마리 이상 또는 대형견은 업체에 가능 여부를 먼저 확인해주세요.",
            "사료, 간식, 배변패드, 복용 중인 약이 있다면 체크인 전에 준비해주시면 좋습니다."
          ]
        },
        {
          title: "숙소 이용시간",
          body: [
            "*체크인 시간: 업체 상담 후 확정",
            "*체크아웃 시간: 업체 상담 후 확정",
            "",
            "운영 시간은 지점별로 다를 수 있으니 예약 전 공식 채널에서 꼭 확인해주세요."
          ]
        },
        {
          title: "게스트 이용 가능 공간/시설",
          body: [
            "♡호텔링 공간: 개별 휴식룸 또는 분리 케어 공간 상담 가능",
            "♡놀이 공간: 실내 놀이, 사회성 케어, 데이케어 병행 여부 확인 가능",
            "♡급식 관리: 보호자가 준비한 사료와 간식 기준으로 급식 상담 가능",
            "♡알림 서비스: 사진 알림, 상태 공유, 응급 연락 방식은 업체별 확인 필요"
          ]
        },
        {
          title: "기타 주의사항",
          body: [
            "♡예방접종 여부, 중성화 여부, 공격성 또는 분리불안 여부는 사전에 꼭 알려주세요.",
            "♡반려견 컨디션에 따라 호텔링이 제한될 수 있습니다.",
            "♡마킹, 배변 실수, 물품 파손 등은 업체 규정에 따라 추가 비용이 발생할 수 있습니다.",
            "♡픽업/드롭오프 가능 여부는 업체별로 다릅니다.",
            "♡실제 객실 사진, 가격, 운영 조건은 업체 공식 채널에서 최종 확인해주세요.",
            "♡궁금한 내용은 예약 전 편하게 문의해주세요."
          ]
        },
        {
          title: "등록 세부 정보",
          body: [
            `발급 지역: ${row.region} ${district}`,
            "허가 유형: 반려동물 위탁/돌봄 업체 확인 필요",
            `업체 확인 채널: ${row.instagram}`
          ]
        }
      ]
    };
  });
}

function reviewsFor(id) {
  const names = ["민지", "서준", "하윤", "도윤", "지우", "현우"];
  return [0, 1, 2, 3].map((step) => ({
    id: `${id}-${step + 1}`,
    author: names[(id + step) % names.length],
    rating: +(4.6 + ((id + step) % 5) * 0.08).toFixed(1),
    date: `2026.0${(step % 5) + 1}.${10 + step}`,
    content: [
      "상담 응답이 빠르고 맡기기 전 확인할 항목이 잘 정리되어 있었어요.",
      "사진 확인 링크가 있어서 분위기를 먼저 보고 문의하기 좋았습니다.",
      "체크인/체크아웃 기준으로 예상 금액이 바로 보여서 편했습니다.",
      "위치와 케어 옵션을 한 화면에서 볼 수 있어 비교하기 쉬웠습니다."
    ][step]
  }));
}

function sendJson(res, status, body) {
  res.writeHead(status, { "Content-Type": "application/json; charset=utf-8" });
  res.end(JSON.stringify(body, null, 2));
}

function readBody(req) {
  return new Promise((resolve, reject) => {
    let data = "";
    req.on("data", (chunk) => {
      data += chunk;
      if (data.length > 1_000_000) req.destroy();
    });
    req.on("end", () => {
      try {
        resolve(data ? JSON.parse(data) : {});
      } catch (error) {
        reject(error);
      }
    });
  });
}

function readJsonFile(filePath, fallback) {
  if (!fs.existsSync(filePath)) return fallback;
  try {
    return JSON.parse(fs.readFileSync(filePath, "utf8"));
  } catch {
    return fallback;
  }
}

function writeJsonFile(filePath, value) {
  fs.mkdirSync(path.dirname(filePath), { recursive: true });
  fs.writeFileSync(filePath, JSON.stringify(value, null, 2));
}

function hashPassword(password, salt = crypto.randomBytes(16).toString("hex")) {
  const hash = crypto.pbkdf2Sync(password, salt, 100000, 32, "sha256").toString("hex");
  return `${salt}:${hash}`;
}

function verifyPassword(password, stored) {
  const [salt, expected] = String(stored).split(":");
  if (!salt || !expected) return false;
  const actual = crypto.pbkdf2Sync(password, salt, 100000, 32, "sha256").toString("hex");
  return crypto.timingSafeEqual(Buffer.from(actual, "hex"), Buffer.from(expected, "hex"));
}

function parseCookies(req) {
  return Object.fromEntries(
    String(req.headers.cookie || "")
      .split(";")
      .map((part) => part.trim())
      .filter(Boolean)
      .map((part) => {
        const index = part.indexOf("=");
        return [part.slice(0, index), decodeURIComponent(part.slice(index + 1))];
      })
  );
}

function publicUser(user) {
  return user ? { id: user.id, name: user.name, email: user.email } : null;
}

function userFromRequest(req) {
  const sid = parseCookies(req).petsure_session;
  if (!sid) return null;
  const userId = sessions.get(sid);
  if (!userId) return null;
  return readJsonFile(USERS_FILE, []).find((user) => user.id === userId) || null;
}

function createSession(res, user) {
  const sid = crypto.randomBytes(24).toString("hex");
  sessions.set(sid, user.id);
  res.setHeader("Set-Cookie", `petsure_session=${encodeURIComponent(sid)}; Path=/; HttpOnly; SameSite=Lax; Max-Age=604800`);
}

function clearSession(req, res) {
  const sid = parseCookies(req).petsure_session;
  if (sid) sessions.delete(sid);
  res.setHeader("Set-Cookie", "petsure_session=; Path=/; HttpOnly; SameSite=Lax; Max-Age=0");
}

function serveFile(res, filePath) {
  fs.readFile(filePath, (error, content) => {
    if (error) {
      res.writeHead(404, { "Content-Type": "text/plain; charset=utf-8" });
      res.end("Not found");
      return;
    }
    const ext = path.extname(filePath);
    res.writeHead(200, { "Content-Type": mimeTypes[ext] || "application/octet-stream" });
    res.end(content);
  });
}

async function handleApi(req, res, pathname) {
  if (req.method === "GET" && pathname === "/api/auth/me") {
    sendJson(res, 200, { user: publicUser(userFromRequest(req)) });
    return true;
  }

  if (req.method === "POST" && pathname === "/api/auth/signup") {
    const body = await readBody(req);
    const name = String(body.name || "").trim();
    const email = String(body.email || "").trim().toLowerCase();
    const password = String(body.password || "");

    if (!name || !email || !password) {
      sendJson(res, 400, { message: "이름, 이메일, 비밀번호를 입력해주세요." });
      return true;
    }
    if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) {
      sendJson(res, 400, { message: "올바른 이메일 주소를 입력해주세요." });
      return true;
    }
    if (password.length < 6) {
      sendJson(res, 400, { message: "비밀번호는 6자 이상이어야 합니다." });
      return true;
    }

    const users = readJsonFile(USERS_FILE, []);
    if (users.some((user) => user.email === email)) {
      sendJson(res, 409, { message: "이미 가입된 이메일입니다." });
      return true;
    }

    const user = {
      id: crypto.randomUUID(),
      name,
      email,
      passwordHash: hashPassword(password),
      createdAt: new Date().toISOString()
    };
    users.push(user);
    writeJsonFile(USERS_FILE, users);
    createSession(res, user);
    sendJson(res, 201, { message: "회원가입이 완료되었습니다.", user: publicUser(user) });
    return true;
  }

  if (req.method === "POST" && pathname === "/api/auth/login") {
    const body = await readBody(req);
    const email = String(body.email || "").trim().toLowerCase();
    const password = String(body.password || "");
    const user = readJsonFile(USERS_FILE, []).find((item) => item.email === email);

    if (!user || !verifyPassword(password, user.passwordHash)) {
      sendJson(res, 401, { message: "이메일 또는 비밀번호가 올바르지 않습니다." });
      return true;
    }

    createSession(res, user);
    sendJson(res, 200, { message: "로그인되었습니다.", user: publicUser(user) });
    return true;
  }

  if (req.method === "POST" && pathname === "/api/auth/logout") {
    clearSession(req, res);
    sendJson(res, 200, { message: "로그아웃되었습니다." });
    return true;
  }

  const hotels = buildHotels();

  if (req.method === "GET" && pathname === "/api/hotels") {
    sendJson(res, 200, hotels);
    return true;
  }

  const hotelMatch = pathname.match(/^\/api\/hotels\/(\d+)$/);
  if (req.method === "GET" && hotelMatch) {
    const hotel = hotels.find((item) => item.id === Number(hotelMatch[1]));
    sendJson(res, hotel ? 200 : 404, hotel || { message: "Hotel not found" });
    return true;
  }

  const reviewMatch = pathname.match(/^\/api\/hotels\/(\d+)\/reviews$/);
  if (req.method === "GET" && reviewMatch) {
    sendJson(res, 200, reviewsFor(Number(reviewMatch[1])));
    return true;
  }

  if (req.method === "POST" && pathname === "/api/bookings") {
    const body = await readBody(req);
    fs.mkdirSync(path.dirname(BOOKINGS_FILE), { recursive: true });
    const current = fs.existsSync(BOOKINGS_FILE)
      ? JSON.parse(fs.readFileSync(BOOKINGS_FILE, "utf8"))
      : [];
    const booking = { id: Date.now(), createdAt: new Date().toISOString(), ...body };
    current.push(booking);
    fs.writeFileSync(BOOKINGS_FILE, JSON.stringify(current, null, 2));
    sendJson(res, 201, { message: "예약 요청이 저장되었습니다. 데모용 데이터입니다.", booking });
    return true;
  }

  return false;
}

const server = http.createServer(async (req, res) => {
  const url = new URL(req.url, `http://${req.headers.host}`);
  const pathname = decodeURIComponent(url.pathname);

  try {
    if (pathname.startsWith("/api/") && await handleApi(req, res, pathname)) return;

    if (pathname === "/") {
      serveFile(res, path.join(ROOT, "index.html"));
      return;
    }

    if (/^\/rooms\/\d+$/.test(pathname)) {
      serveFile(res, path.join(ROOT, "room.html"));
      return;
    }

    const requested = path.normalize(path.join(ROOT, pathname));
    if (!requested.startsWith(ROOT)) {
      res.writeHead(403);
      res.end("Forbidden");
      return;
    }
    serveFile(res, requested);
  } catch (error) {
    sendJson(res, 500, { message: "Server error", detail: error.message });
  }
});

server.listen(PORT, () => {
  console.log(`PAW SURE server running at http://localhost:${PORT}`);
});
