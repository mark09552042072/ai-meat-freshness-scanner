const PROVIDERS = new Set(["gemini", "openai", "claude"]);
const MEATS = new Set(["Chicken", "Beef", "Pork", "Fish"]);
const MAX_BODY_BYTES = 4096;

function jsonResponse(body, status = 200) {
  return new Response(JSON.stringify(body), {
    status,
    headers: { "Content-Type": "application/json; charset=utf-8", "Cache-Control": "no-store" }
  });
}

function optionalNumber(value, min, max) {
  return value === null || (typeof value === "number" && Number.isFinite(value) && value >= min && value <= max);
}

function validateRequest(input) {
  if (!input || typeof input !== "object" || Array.isArray(input)) return "Body must be a JSON object.";
  if (!PROVIDERS.has(input.provider)) return "provider must be gemini, openai, or claude.";
  if (!MEATS.has(input.meat)) return "meat must be Chicken, Beef, Pork, or Fish.";
  const s = input.sensors;
  if (!s || typeof s !== "object" || Array.isArray(s)) return "sensors must be an object.";
  for (const key of ["mq137_raw", "mq135_raw", "mq4_raw"]) {
    if (!optionalNumber(s[key], 0, 32767)) return `${key} must be a non-negative ADS1115 count or null.`;
  }
  if (!optionalNumber(s.temp_c, -40, 85)) return "temp_c must be a number from -40 to 85 or null.";
  if (!optionalNumber(s.humidity, 0, 100)) return "humidity must be a number from 0 to 100 or null.";
  return null;
}

function makePrompt(input) {
  return [
    `Selected meat type: ${input.meat}.`,
    `Sensor readings (unvalidated prototype observations): ${JSON.stringify(input.sensors)}.`,
    "Explain what these readings may indicate for an educational prototype, including uncertainty and sensor cross-sensitivity.",
    "Do not determine or claim that meat is safe, fresh, spoiled, or safe to eat. Gas values are raw ADS1115 counts, not ppm; MQ sensors are not validated meat-spoilage instruments. Ambient temperature/humidity do not establish internal meat temperature or storage history.",
    "Return only a JSON object with exactly these keys: verdict, confidence_score, scientific_reason, zero_waste_tip.",
    "Set verdict exactly to MONITOR ONLY and confidence_score exactly to 0. Keep scientific_reason to at most two short sentences. Give a practical storage or disposal tip without claiming food safety."
  ].join(" ");
}

async function callProvider(provider, prompt, env, signal) {
  const system = "You provide cautious educational explanations of experimental sensor readings. You are not a food-safety authority. Never state or imply that food is safe to eat or spoiled based only on these readings. Return JSON only.";
  let response;
  let extractText;

  if (provider === "gemini") {
    if (!env.GEMINI_API_KEY) throw new Error("Gemini provider is not configured.");
    const url = `https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=${encodeURIComponent(env.GEMINI_API_KEY)}`;
    response = await fetch(url, {
      method: "POST", signal,
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        systemInstruction: { parts: [{ text: system }] },
        contents: [{ parts: [{ text: prompt }] },],
        generationConfig: { responseMimeType: "application/json", maxOutputTokens: 300 }
      })
    });
    extractText = (data) => data.candidates?.[0]?.content?.parts?.[0]?.text;
  } else if (provider === "openai") {
    if (!env.OPENAI_API_KEY) throw new Error("OpenAI provider is not configured.");
    response = await fetch("https://api.openai.com/v1/chat/completions", {
      method: "POST", signal,
      headers: { "Content-Type": "application/json", Authorization: `Bearer ${env.OPENAI_API_KEY}` },
      body: JSON.stringify({
        model: "gpt-4o-mini", response_format: { type: "json_object" },
        messages: [{ role: "system", content: system }, { role: "user", content: prompt }], max_tokens: 300
      })
    });
    extractText = (data) => data.choices?.[0]?.message?.content;
  } else {
    if (!env.ANTHROPIC_API_KEY) throw new Error("Claude provider is not configured.");
    response = await fetch("https://api.anthropic.com/v1/messages", {
      method: "POST", signal,
      headers: { "Content-Type": "application/json", "x-api-key": env.ANTHROPIC_API_KEY, "anthropic-version": "2023-06-01" },
      body: JSON.stringify({
        model: "claude-3-5-haiku-latest", max_tokens: 300, system,
        messages: [{ role: "user", content: prompt }]
      })
    });
    extractText = (data) => data.content?.find((part) => part.type === "text")?.text;
  }

  const data = await response.json().catch(() => ({}));
  if (!response.ok) {
    console.error("Provider request failed", provider, response.status);
    throw new Error("The selected AI provider rejected the request.");
  }
  const text = extractText(data);
  if (typeof text !== "string") throw new Error("The AI provider returned no text.");
  const clean = text.trim().replace(/^```(?:json)?\s*/i, "").replace(/\s*```$/, "");
  let parsed;
  try { parsed = JSON.parse(clean); }
  catch { throw new Error("The AI provider returned invalid JSON."); }
  if (typeof parsed.scientific_reason !== "string" || typeof parsed.zero_waste_tip !== "string") {
    throw new Error("The AI response is missing required fields.");
  }
  return {
    verdict: "MONITOR ONLY", confidence_score: 0,
    scientific_reason: parsed.scientific_reason.slice(0, 500),
    zero_waste_tip: parsed.zero_waste_tip.slice(0, 300)
  };
}

export async function onRequestPost({ request, env }) {
  if (!env.DEMO_TOKEN) return jsonResponse({ error: "API is not configured." }, 503);
  if (request.headers.get("Authorization") !== `Bearer ${env.DEMO_TOKEN}`) {
    return jsonResponse({ error: "Unauthorized." }, 401);
  }
  const length = Number(request.headers.get("Content-Length") || 0);
  if (length > MAX_BODY_BYTES) return jsonResponse({ error: "Request body is too large." }, 413);

  let rawBody;
  let input;
  try {
    rawBody = await request.text();
    if (new TextEncoder().encode(rawBody).length > MAX_BODY_BYTES) return jsonResponse({ error: "Request body is too large." }, 413);
    input = JSON.parse(rawBody);
  } catch {
    return jsonResponse({ error: "Request body must be valid JSON." }, 400);
  }
  const validationError = validateRequest(input);
  if (validationError) return jsonResponse({ error: validationError }, 400);

  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 20000);
  try {
    const result = await callProvider(input.provider, makePrompt(input), env, controller.signal);
    return jsonResponse(result);
  } catch (error) {
    console.error("Analysis request failed", error instanceof Error ? error.message : "Unknown error");
    return jsonResponse({ error: error instanceof Error ? error.message : "Analysis failed." }, 502);
  } finally {
    clearTimeout(timeout);
  }
}
