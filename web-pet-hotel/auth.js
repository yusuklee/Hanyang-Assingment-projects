const authState = {
  mode: "login",
  user: null
};

function authModalMarkup() {
  return `
    <section id="authModal" class="auth-modal" aria-hidden="true">
      <div class="auth-backdrop" data-close-auth></div>
      <article class="auth-box" role="dialog" aria-modal="true" aria-labelledby="authTitle">
        <button class="auth-close" type="button" data-close-auth aria-label="닫기">x</button>
        <p class="eyebrow">PAW SURE</p>
        <h2 id="authTitle">로그인</h2>
        <form id="authForm" class="auth-form">
          <label id="nameField">이름<input id="authName" name="name" autocomplete="name" /></label>
          <label>이메일<input id="authEmail" name="email" type="email" autocomplete="email" required /></label>
          <label>비밀번호<input id="authPassword" name="password" type="password" autocomplete="current-password" required /></label>
          <button class="reserve-button" type="submit" id="authSubmit">로그인</button>
        </form>
        <p id="authMessage" class="auth-message" aria-live="polite"></p>
        <button id="authSwitch" class="auth-switch" type="button">회원가입하기</button>
      </article>
    </section>
  `;
}

function ensureAuthModal() {
  if (!document.getElementById("authModal")) {
    document.body.insertAdjacentHTML("beforeend", authModalMarkup());
    document.getElementById("authForm").addEventListener("submit", submitAuth);
    document.getElementById("authSwitch").addEventListener("click", () => {
      setAuthMode(authState.mode === "login" ? "signup" : "login");
    });
    document.getElementById("authModal").addEventListener("click", (event) => {
      if (event.target.matches("[data-close-auth]")) closeAuthModal();
    });
  }
}

function setAuthMode(mode) {
  authState.mode = mode;
  const isSignup = mode === "signup";
  document.getElementById("authTitle").textContent = isSignup ? "회원가입" : "로그인";
  document.getElementById("authSubmit").textContent = isSignup ? "회원가입" : "로그인";
  document.getElementById("authSwitch").textContent = isSignup ? "이미 계정이 있어요" : "회원가입하기";
  document.getElementById("nameField").style.display = isSignup ? "grid" : "none";
  document.getElementById("authPassword").autocomplete = isSignup ? "new-password" : "current-password";
  document.getElementById("authMessage").textContent = "";
}

function openAuthModal(mode) {
  ensureAuthModal();
  setAuthMode(mode);
  document.getElementById("authForm").reset();
  document.getElementById("authModal").classList.add("open");
  document.getElementById("authModal").setAttribute("aria-hidden", "false");
  document.body.style.overflow = "hidden";
}

function closeAuthModal() {
  const modal = document.getElementById("authModal");
  if (!modal) return;
  modal.classList.remove("open");
  modal.setAttribute("aria-hidden", "true");
  document.body.style.overflow = "";
}

async function submitAuth(event) {
  event.preventDefault();
  const message = document.getElementById("authMessage");
  const payload = {
    name: document.getElementById("authName").value.trim(),
    email: document.getElementById("authEmail").value.trim(),
    password: document.getElementById("authPassword").value
  };
  const endpoint = authState.mode === "signup" ? "/api/auth/signup" : "/api/auth/login";

  const response = await fetch(endpoint, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload)
  });
  const result = await response.json();

  if (!response.ok) {
    message.textContent = result.message || "처리 중 문제가 발생했습니다.";
    return;
  }

  authState.user = result.user;
  closeAuthModal();
  renderAuthButtons();
}

async function logout() {
  await fetch("/api/auth/logout", { method: "POST" });
  authState.user = null;
  renderAuthButtons();
}

function renderAuthButtons() {
  document.querySelectorAll("[data-auth-area]").forEach((area) => {
    if (authState.user) {
      area.innerHTML = `
        <button class="ghost-button auth-user" type="button">${authState.user.name}님</button>
        <button class="solid-button" type="button" data-auth-logout>로그아웃</button>
      `;
    } else {
      area.innerHTML = `
        <button class="ghost-button" type="button" data-auth="login">로그인</button>
        <button class="solid-button" type="button" data-auth="signup">회원가입</button>
      `;
    }
  });
}

async function initAuth() {
  document.querySelectorAll(".account-actions").forEach((area) => {
    area.setAttribute("data-auth-area", "");
  });

  const response = await fetch("/api/auth/me");
  const result = await response.json();
  authState.user = result.user;
  renderAuthButtons();

  document.addEventListener("click", (event) => {
    const authButton = event.target.closest("[data-auth]");
    if (authButton) openAuthModal(authButton.dataset.auth);
    if (event.target.closest("[data-auth-logout]")) logout();
  });

  document.addEventListener("keydown", (event) => {
    if (event.key === "Escape") closeAuthModal();
  });
}

initAuth();
