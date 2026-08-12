const INF = 999999;

// Application State
let locations = [];
let teams = [];
let emergencies = [];
let graph = [];

// Initialize Local Storage & Data
document.addEventListener("DOMContentLoaded", () => {
  loadData();
  updateUI();
});

function saveData() {
  localStorage.setItem("rescue_locations", JSON.stringify(locations));
  localStorage.setItem("rescue_teams", JSON.stringify(teams));
  localStorage.setItem("rescue_emergencies", JSON.stringify(emergencies));
  localStorage.setItem("rescue_graph", JSON.stringify(graph));
}

function loadData() {
  locations = JSON.parse(localStorage.getItem("rescue_locations")) || [];
  teams = JSON.parse(localStorage.getItem("rescue_teams")) || [];
  emergencies = JSON.parse(localStorage.getItem("rescue_emergencies")) || [];
  graph = JSON.parse(localStorage.getItem("rescue_graph")) || [];
}

function showTab(tabName) {
  document.querySelectorAll(".tab-btn").forEach(btn => btn.classList.remove("active"));
  document.querySelectorAll(".form-tab").forEach(form => form.classList.remove("active"));

  event.target.classList.add("active");
  document.getElementById(`form-${tabName}`).classList.add("active");
}

function resizeGraph() {
  const n = locations.length;
  let newGraph = Array(n).fill(0).map(() => Array(n).fill(0));
  for (let i = 0; i < Math.min(graph.length, n); i++) {
    for (let j = 0; j < Math.min(graph[i].length, n); j++) {
      newGraph[i][j] = graph[i][j];
    }
  }
  graph = newGraph;
}

/* ---------------- FORM HANDLERS ---------------- */

function handleAddLocation(e) {
  e.preventDefault();
  const name = document.getElementById("loc-name").value.trim();
  if (locations.includes(name)) return alert("Location already exists!");

  locations.push(name);
  resizeGraph();
  saveData();
  updateUI();
  e.target.reset();
}

function handleAddRoad(e) {
  e.preventDefault();
  const u = parseInt(document.getElementById("road-from").value);
  const v = parseInt(document.getElementById("road-to").value);
  const cost = parseInt(document.getElementById("road-time").value);

  if (u === v) return alert("Cannot connect location to itself.");

  graph[u][v] = cost;
  graph[v][u] = cost;
  saveData();
  updateUI();
  e.target.reset();
}

function handleAddTeam(e) {
  e.preventDefault();
  const id = document.getElementById("team-id").value.trim();
  if (teams.some(t => t.id === id)) return alert("Team ID exists.");

  teams.push({
    id: id,
    type: document.getElementById("team-type").value.trim(),
    location: parseInt(document.getElementById("team-loc").value),
    available: true
  });

  saveData();
  updateUI();
  e.target.reset();
}

function handleAddEmergency(e) {
  e.preventDefault();
  const id = document.getElementById("em-id").value.trim();
  if (emergencies.some(e => e.id === id)) return alert("Emergency ID exists.");

  emergencies.push({
    id: id,
    type: document.getElementById("em-type").value.trim(),
    location: parseInt(document.getElementById("em-loc").value),
    severity: parseInt(document.getElementById("em-severity").value),
    people: parseInt(document.getElementById("em-people").value),
    handled: false
  });

  saveData();
  updateUI();
  e.target.reset();
}

/* ---------------- ALGORITHMS ---------------- */

function getPriority(e) {
  return e.severity * 10 + e.people;
}

function getHighestPriorityIndex() {
  let best = -1, bestScore = -1;
  emergencies.forEach((e, idx) => {
    if (!e.handled) {
      let score = getPriority(e);
      if (score > bestScore) {
        bestScore = score;
        best = idx;
      }
    }
  });
  return best;
}

function dijkstra(source, destination) {
  const n = locations.length;
  let distance = Array(n).fill(INF);
  let visited = Array(n).fill(false);
  let parent = Array(n).fill(-1);

  distance[source] = 0;

  for (let i = 0; i < n; i++) {
    let current = -1, minDist = INF;
    for (let j = 0; j < n; j++) {
      if (!visited[j] && distance[j] < minDist) {
        minDist = distance[j];
        current = j;
      }
    }

    if (current === -1) break;
    visited[current] = true;

    for (let j = 0; j < n; j++) {
      if (graph[current][j] > 0 && !visited[j]) {
        let newDist = distance[current] + graph[current][j];
        if (newDist < distance[j]) {
          distance[j] = newDist;
          parent[j] = current;
        }
      }
    }
  }

  if (distance[destination] === INF) return { distance: -1, path: [] };

  let path = [], node = destination;
  while (node !== -1) {
    path.push(node);
    node = parent[node];
  }
  path.reverse();

  return { distance: distance[destination], path };
}

/* ---------------- DISPATCH OPERATIONS ---------------- */

function deployTeam() {
  const emIndex = getHighestPriorityIndex();
  const consoleBox = document.getElementById("output-box");

  if (emIndex === -1) {
    consoleBox.innerHTML = `<p style="color: #f87171;">❌ No waiting emergencies found.</p>`;
    return;
  }

  const em = emergencies[emIndex];
  let bestTeam = -1, bestDistance = INF, bestPath = [];

  teams.forEach((team, idx) => {
    if (team.available) {
      let res = dijkstra(team.location, em.location);
      if (res.distance !== -1 && res.distance < bestDistance) {
        bestDistance = res.distance;
        bestTeam = idx;
        bestPath = res.path;
      }
    }
  });

  if (bestTeam === -1) {
    consoleBox.innerHTML = `
      <p style="color: #f87171;">⚠️ <strong>DEPLOYMENT FAILED</strong></p>
      <p>Emergency Target: ${em.id} (${em.type})</p>
      <p>Reason: No available team can reach target location.</p>
    `;
    return;
  }

  // Update State
  teams[bestTeam].available = false;
  emergencies[emIndex].handled = true;
  saveData();
  updateUI();

  const routeStr = bestPath.map(p => locations[p]).join(" ➔ ");

  consoleBox.innerHTML = `
    <p style="color: #34d399;">✅ <strong>RESCUE DEPLOYED SUCCESSFULLY</strong></p>
    <p>-----------------------------------</p>
    <p><strong>Emergency:</strong> ${em.id} (${em.type}) | Priority: ${getPriority(em)}</p>
    <p><strong>Assigned Team:</strong> ${teams[bestTeam].id} (${teams[bestTeam].type})</p>
    <p><strong>Route:</strong> ${routeStr}</p>
    <p><strong>Travel Time:</strong> ${bestDistance} mins</p>
  `;
}

function compareStrategies() {
  const consoleBox = document.getElementById("output-box");
  const prioIdx = getHighestPriorityIndex();

  if (prioIdx === -1) {
    consoleBox.innerHTML = `<p>No active emergencies to evaluate.</p>`;
    return;
  }

  let nearestIdx = -1, nearestDist = INF;

  teams.forEach(t => {
    if (t.available) {
      emergencies.forEach((e, idx) => {
        if (!e.handled) {
          let res = dijkstra(t.location, e.location);
          if (res.distance !== -1 && res.distance < nearestDist) {
            nearestDist = res.distance;
            nearestIdx = idx;
          }
        }
      });
    }
  });

  const pEm = emergencies[prioIdx];
  const nEm = nearestIdx !== -1 ? emergencies[nearestIdx] : null;

  consoleBox.innerHTML = `
    <p style="color: #60a5fa;">📊 <strong>STRATEGY COMPARISON</strong></p>
    <p>-----------------------------------</p>
    <p><strong>Greedy Priority Strategy:</strong> Target ${pEm.id} (Priority: ${getPriority(pEm)})</p>
    <p><em>Reason: Focuses on emergency severity and lives at risk.</em></p>
    <br>
    <p><strong>Nearest-First Strategy:</strong> Target ${nEm ? nEm.id : 'N/A'} (Dist: ${nearestDist !== INF ? nearestDist + ' mins' : 'N/A'})</p>
    <p><em>Reason: Pick the closest node regardless of situation score.</em></p>
    <br>
    <p style="color: #facc15;"><strong>RECOMMENDED: Greedy Priority + Dijkstra</strong></p>
  `;
}

function releaseTeam(id) {
  const team = teams.find(t => t.id === id);
  if (team) {
    team.available = true;
    saveData();
    updateUI();
  }
}

/* ---------------- RENDER DASHBOARDS ---------------- */

function updateUI() {
  // Update Select Dropdowns
  const selects = ['road-from', 'road-to', 'team-loc', 'em-loc'];
  selects.forEach(sId => {
    const el = document.getElementById(sId);
    const val = el.value;
    el.innerHTML = sId.startsWith('road') ? `<option value="">Select...</option>` : `<option value="">Location...</option>`;
    locations.forEach((loc, i) => {
      el.innerHTML += `<option value="${i}">${loc}</option>`;
    });
    el.value = val;
  });

  // Render Locations & Network
  const locList = document.getElementById("list-locations");
  locList.innerHTML = locations.map((loc, i) => {
    let connections = [];
    for (let j = 0; j < locations.length; j++) {
      if (graph[i][j] > 0) connections.push(`${locations[j]} (${graph[i][j]}m)`);
    }
    return `<li><strong>${loc}</strong> <span>${connections.join(', ') || 'No links'}</span></li>`;
  }).join('') || '<li>No locations added</li>';

  // Render Rescue Teams
  const teamList = document.getElementById("list-teams");
  teamList.innerHTML = teams.map(t => `
    <li>
      <div>
        <strong>${t.id}</strong> (${t.type}) - ${locations[t.location]}
      </div>
      <div>
        ${t.available 
          ? `<span class="badge badge-avail">AVAILABLE</span>` 
          : `<button onclick="releaseTeam('${t.id}')" class="badge badge-busy" style="cursor:pointer;border:none;">SET FREE</button>`}
      </div>
    </li>
  `).join('') || '<li>No teams added</li>';

  // Render Emergencies
  const emList = document.getElementById("list-emergencies");
  emList.innerHTML = emergencies.filter(e => !e.handled).map(e => `
    <li>
      <div>
        <strong>${e.id}</strong> [${e.type}] - ${locations[e.location]}
      </div>
      <span class="badge badge-busy">Prio: ${getPriority(e)}</span>
    </li>
  `).join('') || '<li>No active emergencies</li>';
}
