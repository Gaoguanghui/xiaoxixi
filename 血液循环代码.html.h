<!DOCTYPE html>
<html lang="zh-CN">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0"/>
  <title>医疗科幻AR - 人体血液循环动态演示</title>
  <link href="https://fonts.googleapis.com/css2?family=Orbitron:wght@400;500;700&display=swap" rel="stylesheet">
  <script src="https://cdn.jsdelivr.net/npm/three@0.128.0/build/three.min.js"></script>
  <script src="https://cdnjs.cloudflare.com/ajax/libs/gsap/3.11.4/gsap.min.js"></script>
  <script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/controls/OrbitControls.js"></script>
  
  <!-- 后处理着色器依赖 -->
  <script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/shaders/CopyShader.js"></script>
  <script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/shaders/LuminosityHighPassShader.js"></script>
  
  <!-- 后处理核心依赖 -->
  <script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/postprocessing/EffectComposer.js"></script>
  <script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/postprocessing/RenderPass.js"></script>
  <script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/postprocessing/ShaderPass.js"></script>
  <script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/postprocessing/UnrealBloomPass.js"></script>
  
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { 
      overflow: hidden; 
      font-family: 'Orbitron', 'Microsoft Yahei', sans-serif;
      background: #000;
      perspective: 1000px;
      opacity: 0;
      transition: opacity 1s ease;
    }
    
    /* 动态星云背景 */
    #nebula-bg {
      position: fixed;
      top: 0;
      left: 0;
      width: 100%;
      height: 100%;
      z-index: 0;
      background: radial-gradient(circle at center, #0a192f 0%, #020610 100%);
      background-image: 
        radial-gradient(circle at 15% 50%, rgba(0, 247, 255, 0.05) 0%, transparent 50%),
        radial-gradient(circle at 85% 30%, rgba(255, 0, 128, 0.05) 0%, transparent 50%);
    }
    
    #container { 
      width: 100vw; 
      height: 100vh; 
      position: relative;
      z-index: 1;
      transform-style: preserve-3d;
    }
    
    #canvas { 
      width: 100%; 
      height: 100%; 
      display: block;
      filter: drop-shadow(0 0 20px rgba(0, 255, 255, 0.15));
    }
    
    /* 玻璃态控制面板 */
    .control-panel {
      position: absolute;
      top: 50%;
      right: 20px;
      transform: translateY(-50%);
      background: rgba(10, 25, 47, 0.4);
      backdrop-filter: blur(12px) saturate(180%);
      border: 1px solid rgba(0, 247, 255, 0.3);
      border-radius: 16px;
      padding: 16px;
      z-index: 10;
      box-shadow: 0 8px 32px rgba(0, 0, 0, 0.5), inset 0 0 20px rgba(0, 247, 255, 0.1);
      transition: all 0.3s cubic-bezier(0.25, 0.8, 0.25, 1);
    }
    
    .control-panel:hover {
      background: rgba(10, 25, 47, 0.6);
      box-shadow: 0 12px 40px rgba(0, 247, 255, 0.2), inset 0 0 30px rgba(0, 247, 255, 0.15);
    }
    
    .btn-group {
      display: flex;
      flex-direction: column;
      gap: 12px;
      margin-bottom: 16px;
    }

    .btn-group-row {
      display: flex;
      flex-direction: row;
      gap: 8px;
      justify-content: space-between;
    }
    
    .glass-btn {
      background: rgba(0, 247, 255, 0.05);
      border: 1px solid rgba(0, 247, 255, 0.2);
      border-radius: 8px;
      padding: 10px 16px;
      color: #00f7ff;
      font-family: 'Orbitron', sans-serif;
      font-size: 13px;
      font-weight: 500;
      letter-spacing: 1px;
      cursor: pointer;
      transition: all 0.3s ease;
      text-shadow: 0 0 8px rgba(0, 247, 255, 0.4);
      box-shadow: 0 4px 12px rgba(0, 0, 0, 0.2);
      position: relative;
      overflow: hidden;
    }

    .glass-btn::before {
      content: '';
      position: absolute;
      top: 0; left: -100%; width: 100%; height: 100%;
      background: linear-gradient(90deg, transparent, rgba(0, 247, 255, 0.2), transparent);
      transition: left 0.5s ease;
    }
    
    .glass-btn:hover {
      background: rgba(0, 247, 255, 0.15);
      transform: scale(1.02) translateY(-2px);
      box-shadow: 0 6px 20px rgba(0, 247, 255, 0.3);
    }

    .glass-btn:hover::before {
      left: 100%;
    }
    
    .glass-btn.active {
      background: rgba(0, 247, 255, 0.3);
      border-color: #00f7ff;
      box-shadow: 0 0 25px rgba(0, 247, 255, 0.6);
      color: #fff;
    }

    .panel-title {
      color: #00f7ff;
      font-size: 12px;
      margin-bottom: 10px;
      opacity: 0.8;
      text-transform: uppercase;
      letter-spacing: 2px;
    }
    
    /* 数据面板 */
    .data-panel {
      position: absolute;
      bottom: 20px;
      left: 20px;
      background: rgba(10, 25, 47, 0.4);
      backdrop-filter: blur(12px) saturate(180%);
      border: 1px solid rgba(0, 247, 255, 0.3);
      border-radius: 16px;
      padding: 16px;
      z-index: 10;
      box-shadow: 0 8px 32px rgba(0, 0, 0, 0.5);
      display: flex;
      flex-direction: column;
      gap: 10px;
      min-width: 200px;
    }
    
    .data-item {
      display: flex;
      justify-content: space-between;
      align-items: center;
      border-bottom: 1px solid rgba(0, 247, 255, 0.1);
      padding-bottom: 6px;
    }
    
    .data-label {
      color: #88ccff;
      font-size: 12px;
      letter-spacing: 1px;
    }
    
    .data-value {
      color: #00f7ff;
      font-size: 16px;
      font-weight: 700;
      text-shadow: 0 0 10px rgba(0, 247, 255, 0.6);
    }
    
    /* 语音提示 */
    .speech-bubble {
      position: absolute;
      top: 30px;
      left: 50%;
      transform: translateX(-50%);
      background: rgba(10, 25, 47, 0.6);
      backdrop-filter: blur(12px) saturate(180%);
      border: 1px solid rgba(0, 247, 255, 0.4);
      border-radius: 16px;
      padding: 16px 24px;
      z-index: 10;
      box-shadow: 0 8px 32px rgba(0, 247, 255, 0.2);
      max-width: 60%;
      text-align: center;
      color: #e0ffff;
      font-size: 14px;
      letter-spacing: 1px;
      line-height: 1.6;
      opacity: 0;
      transition: opacity 0.5s ease, transform 0.5s ease;
      transform: translate(-50%, -20px);
    }
    
    .speech-bubble.show {
      opacity: 1;
      transform: translate(-50%, 0);
    }
    
    /* 运动强度面板 */
    .exercise-panel {
      position: absolute;
      top: 20px;
      right: 20px;
      background: rgba(10, 25, 47, 0.4);
      backdrop-filter: blur(12px) saturate(180%);
      border: 1px solid rgba(0, 247, 255, 0.3);
      border-radius: 16px;
      padding: 16px;
      z-index: 10;
      box-shadow: 0 8px 32px rgba(0, 0, 0, 0.5);
      display: flex;
      flex-direction: column;
      gap: 12px;
      align-items: center;
    }
    
    .exercise-icon {
      width: 50px;
      height: 50px;
      background: rgba(0, 247, 255, 0.1);
      border-radius: 50%;
      display: flex;
      justify-content: center;
      align-items: center;
      cursor: pointer;
      transition: all 0.3s ease;
      box-shadow: 0 0 15px rgba(0, 247, 255, 0.2);
      border: 1px solid rgba(0, 247, 255, 0.3);
    }
    
    .exercise-icon:hover {
      background: rgba(0, 247, 255, 0.2);
      transform: scale(1.1);
      box-shadow: 0 0 25px rgba(0, 247, 255, 0.5);
    }
    
    .exercise-icon svg {
      width: 28px;
      height: 28px;
      fill: #00f7ff;
    }
    
    .exercise-levels {
      display: flex;
      gap: 8px;
    }
    
    .exercise-level {
      width: 32px;
      height: 32px;
      border-radius: 50%;
      background: rgba(255, 255, 255, 0.05);
      border: 1px solid rgba(0, 247, 255, 0.2);
      display: flex;
      justify-content: center;
      align-items: center;
      color: #88ccff;
      font-size: 12px;
      cursor: pointer;
      transition: all 0.3s ease;
    }
    
    .exercise-level:hover {
      background: rgba(0, 247, 255, 0.15);
      color: #00f7ff;
    }
    
    .exercise-level.active {
      background: rgba(0, 247, 255, 0.4);
      color: #fff;
      border-color: #00f7ff;
      box-shadow: 0 0 15px rgba(0, 247, 255, 0.6);
    }
  </style>
</head>
<body>
  <div id="nebula-bg"></div>
  
  <div id="container">
    <canvas id="canvas"></canvas>
    
    <!-- 语音气泡 -->
    <div class="speech-bubble" id="speech-bubble">正在初始化全息AR医疗系统...</div>
    
    <!-- 控制面板 -->
    <div class="control-panel">
      <div class="panel-title">系统视图模式</div>
      <div class="btn-group">
        <button class="glass-btn active" id="btn-global">全身全息概览</button>
        <button class="glass-btn" id="btn-heart">心脏深度解析</button>
        <button class="glass-btn" id="btn-systemic">体循环(红)追踪</button>
        <button class="glass-btn" id="btn-pulmonary">肺循环(蓝)追踪</button>
      </div>
      
      <div class="panel-title" style="margin-top: 20px;">血流速率控制</div>
      <div class="btn-group-row">
        <button class="glass-btn" id="btn-speed-05">0.5x</button>
        <button class="glass-btn active" id="btn-speed-1">1x</button>
        <button class="glass-btn" id="btn-speed-15">1.5x</button>
        <button class="glass-btn" id="btn-speed-2">2x</button>
      </div>
      
      <div class="panel-title" style="margin-top: 20px;">AR模型控制</div>
      <div class="btn-group">
        <button class="glass-btn active" id="btn-layers">全息人体外壳: 开</button>
        <button class="glass-btn" id="btn-pathology">病理学对比: 关</button>
      </div>

      <div class="panel-title" style="margin-top: 20px; border-top: 1px solid rgba(0, 247, 255, 0.2); padding-top: 15px;">模块导航</div>
      <div class="btn-group">
        <button class="glass-btn" id="btn-back" style="background: rgba(255, 255, 255, 0.1); border-color: rgba(255, 255, 255, 0.3); color: #fff;">
          返回经典模拟模式
        </button>
      </div>
    </div>

      <div class="panel-title" style="margin-top: 20px; border-top: 1px solid rgba(0, 247, 255, 0.2); padding-top: 15px;">模块导航</div>
      <div class="btn-group">
        <button class="glass-btn" id="btn-back" style="background: rgba(255, 255, 255, 0.1); border-color: rgba(255, 255, 255, 0.3); color: #fff;">
          返回经典模拟模式
        </button>
      </div>
    </div>
    
    <!-- 数据面板 -->
    <div class="data-panel">
      <div class="data-item">
        <span class="data-label">实时心率 (HR)</span>
        <span class="data-value" id="heart-rate">75 bpm</span>
      </div>
      <div class="data-item">
        <span class="data-label">循环流速</span>
        <span class="data-value" id="circulation-time">100%</span>
      </div>
      <div class="data-item">
        <span class="data-label">血氧饱和度</span>
        <span class="data-value" id="oxygen-sat">98%</span>
      </div>
    </div>
    
    <!-- 运动强度面板 -->
    <div class="exercise-panel">
      <div class="exercise-icon" id="exercise-icon" title="调节运动负荷">
        <svg viewBox="0 0 24 24">
          <path d="M13.5 5.5c1.1 0 2-.9 2-2s-.9-2-2-2-2 .9-2 2 .9 2 2 2zM9.8 8.9L7 23h2.1l1.8-8 2.1 2v6h2v-7.5l-2.1-2 .6-3C14.8 12 16.8 13 19 13v-2c-1.9 0-3.5-1-4.3-2.4l-1-1.6c-.4-.6-1-1-1.7-1-.3 0-.5.1-.8.1L6 8.3V13h2V9.6l1.8-.7"/>
        </svg>
      </div>
      <div class="exercise-levels">
        <div class="exercise-level active" data-level="0">静</div>
        <div class="exercise-level" data-level="1">轻</div>
        <div class="exercise-level" data-level="2">中</div>
        <div class="exercise-level" data-level="3">高</div>
      </div>
    </div>
  </div>

  <script>
    // 全局变量
    let scene, camera, renderer, composer, controls;
    let heartModel, humanBodyGroup;
    let vessels = [];
    let bloodParticles = [];
    let paths = [];
    
    let currentView = 'global';
    let currentSpeed = 1;
    let exerciseLevel = 0;
    let showHumanShell = true;
    let pathologyMode = false;
    
    // 语音合成
    let speechSynth = window.speechSynthesis;
    let speechUtterance = new SpeechSynthesisUtterance();
    speechUtterance.lang = 'zh-CN';
    speechUtterance.rate = 1.1;
    speechUtterance.pitch = 1;

    // 颜色常量
    const COLOR_ARTERY = 0xff2244;
    const COLOR_VEIN = 0x2288ff;
    const COLOR_HOLO = 0x00f7ff;

    function init() {
      // 整体渐入
      document.body.style.opacity = 1;

      // 1. 场景设置
      // 整体渐入
      document.body.style.opacity = 1;

      // 1. 场景设置
      scene = new THREE.Scene();
      scene.fog = new THREE.FogExp2(0x020610, 0.005);
      
      // 2. 相机设置
      camera = new THREE.PerspectiveCamera(60, window.innerWidth / window.innerHeight, 0.1, 1000);
      camera.position.set(0, 10, 80);
      
      // 3. 渲染器设置
      renderer = new THREE.WebGLRenderer({ canvas: document.getElementById('canvas'), antialias: true, alpha: true });
      renderer.setSize(window.innerWidth, window.innerHeight);
      renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
      renderer.toneMapping = THREE.ReinhardToneMapping;
      
      // 4. 后处理 (科幻辉光)
      // 只有在所有依赖加载完成后才初始化
      try {
          composer = new THREE.EffectComposer(renderer);
          const renderPass = new THREE.RenderPass(scene, camera);
          composer.addPass(renderPass);
          const bloomPass = new THREE.UnrealBloomPass(
            new THREE.Vector2(window.innerWidth, window.innerHeight),
            1.8, // 强度
            0.5, // 半径
            0.8  // 阈值
          );
          composer.addPass(bloomPass);
      } catch (e) {
          console.error("后处理初始化失败:", e);
      }
      
      // 5. 控制器
      controls = new THREE.OrbitControls(camera, renderer.domElement);
      controls.enableDamping = true;
      controls.dampingFactor = 0.05;
      controls.maxDistance = 150;
      controls.minDistance = 10;
      controls.target.set(0, 5, 0);
      
      // 6. 光源
      const ambientLight = new THREE.AmbientLight(0x112233);
      scene.add(ambientLight);
      
      const directionalLight = new THREE.DirectionalLight(0xffffff, 1);
      directionalLight.position.set(10, 20, 20);
      scene.add(directionalLight);
      
      const holoLight = new THREE.PointLight(COLOR_HOLO, 2, 100);
      holoLight.position.set(0, 15, 10);
      scene.add(holoLight);
      
      // 7. 创建模型
      createHumanHologram();
      createHeart();
      createVascularSystem();
      
      // 8. 事件监听
      addEventListeners();
      
      // 9. 启动动画
      animate();
      
      // 10. 开场
      setTimeout(() => {
        playIntro();
      }, 1000);
    }
    
    // 创建全息科幻人体外壳
    function createHumanHologram() {
      humanBodyGroup = new THREE.Group();
      
      const material = new THREE.LineBasicMaterial({
        color: COLOR_HOLO,
        transparent: true,
        opacity: 0.15,
        blending: THREE.AdditiveBlending
      });

      function addBodyPart(geom, y, z = 0) {
        const edges = new THREE.EdgesGeometry(geom);
        const line = new THREE.LineSegments(edges, material.clone());
        line.position.set(0, y, z);
        humanBodyGroup.add(line);
      }

      // 头部
      addBodyPart(new THREE.SphereGeometry(4, 16, 16), 28);
      // 脖子
      addBodyPart(new THREE.CylinderGeometry(1.5, 2, 3, 12), 23.5);
      // 躯干
      addBodyPart(new THREE.CylinderGeometry(8, 6.5, 18, 16), 13);
      // 骨盆
      addBodyPart(new THREE.CylinderGeometry(6.5, 7, 6, 16), 1);
      
      // 手臂 (左右)
      const armGeom = new THREE.CylinderGeometry(1.8, 1.2, 20, 12);
      const leftArmEdges = new THREE.EdgesGeometry(armGeom);
      const leftArm = new THREE.LineSegments(leftArmEdges, material.clone());
      leftArm.position.set(-11, 12, 0);
      leftArm.rotation.z = 0.2;
      humanBodyGroup.add(leftArm);
      
      const rightArm = new THREE.LineSegments(leftArmEdges, material.clone());
      rightArm.position.set(11, 12, 0);
      rightArm.rotation.z = -0.2;
      humanBodyGroup.add(rightArm);
      
      // 腿部 (左右)
      const legGeom = new THREE.CylinderGeometry(3, 2, 26, 12);
      const legEdges = new THREE.EdgesGeometry(legGeom);
      const leftLeg = new THREE.LineSegments(legEdges, material.clone());
      leftLeg.position.set(-3.5, -15, 0);
      humanBodyGroup.add(leftLeg);
      
      const rightLeg = new THREE.LineSegments(legEdges, material.clone());
      rightLeg.position.set(3.5, -15, 0);
      humanBodyGroup.add(rightLeg);
      
      scene.add(humanBodyGroup);
    }
    
    // 创建心脏模型
    function createHeart() {
      const geometry = new THREE.IcosahedronGeometry(3.5, 2);
      const material = new THREE.MeshPhongMaterial({
        color: COLOR_ARTERY,
        emissive: 0x550000,
        shininess: 100,
        wireframe: false,
        transparent: true,
        opacity: 0.9
      });
      
      heartModel = new THREE.Mesh(geometry, material);
      heartModel.position.set(1.5, 15, 2);
      
      const coreGeom = new THREE.IcosahedronGeometry(2, 1);
      const coreMat = new THREE.MeshBasicMaterial({ color: 0xffaaaa, wireframe: true });
      const core = new THREE.Mesh(coreGeom, coreMat);
      heartModel.add(core);
      
      scene.add(heartModel);
    }
    
    // 创建血管系统和血流路径
    function createVascularSystem() {
      const arteryMat = new THREE.MeshBasicMaterial({ color: COLOR_ARTERY, transparent: true, opacity: 0.4, blending: THREE.AdditiveBlending });
      const veinMat = new THREE.MeshBasicMaterial({ color: COLOR_VEIN, transparent: true, opacity: 0.4, blending: THREE.AdditiveBlending });
      
      const heartPos = new THREE.Vector3(1.5, 15, 2);
      const rightHeartPos = new THREE.Vector3(0, 15, 1.5);
      
      const arteryPaths = [
        [heartPos, new THREE.Vector3(1.5, 19, 1), new THREE.Vector3(0, 23.5, 0), new THREE.Vector3(0, 28, 0)],
        [heartPos, new THREE.Vector3(-2, 18, 0), new THREE.Vector3(-8, 17, 0), new THREE.Vector3(-12, 12, 0), new THREE.Vector3(-14, 2, 0)],
        [heartPos, new THREE.Vector3(4, 18, 0), new THREE.Vector3(8, 17, 0), new THREE.Vector3(12, 12, 0), new THREE.Vector3(14, 2, 0)],
        [heartPos, new THREE.Vector3(1, 10, 0), new THREE.Vector3(0, 2, 0), new THREE.Vector3(-3.5, -5, 0), new THREE.Vector3(-3.5, -25, 0)],
        [heartPos, new THREE.Vector3(1, 10, 0), new THREE.Vector3(0, 2, 0), new THREE.Vector3(3.5, -5, 0), new THREE.Vector3(3.5, -25, 0)]
      ];
      
      const veinPaths = [
        [new THREE.Vector3(0, 28, 0), new THREE.Vector3(-1, 23.5, 0), new THREE.Vector3(-1, 19, 1), rightHeartPos],
        [new THREE.Vector3(-14, 2, 0), new THREE.Vector3(-12, 12, 0), new THREE.Vector3(-8, 16, 0), rightHeartPos],
        [new THREE.Vector3(14, 2, 0), new THREE.Vector3(12, 12, 0), new THREE.Vector3(8, 16, 0), rightHeartPos],
        [new THREE.Vector3(-3.5, -25, 0), new THREE.Vector3(-3.5, -5, 0), new THREE.Vector3(-1, 2, 0), rightHeartPos],
        [new THREE.Vector3(3.5, -25, 0), new THREE.Vector3(3.5, -5, 0), new THREE.Vector3(-1, 2, 0), rightHeartPos]
      ];
      
      const lungsLeft = new THREE.Vector3(-4, 14, -2);
      const lungsRight = new THREE.Vector3(5, 14, -2);
      
      const pulmArteryPaths = [
        [rightHeartPos, new THREE.Vector3(0, 16, 0), lungsLeft],
        [rightHeartPos, new THREE.Vector3(2, 16, 0), lungsRight]
      ];
      
      const pulmVeinPaths = [
        [lungsLeft, new THREE.Vector3(-2, 15, 1), heartPos],
        [lungsRight, new THREE.Vector3(3, 15, 1), heartPos]
      ];

      function buildVessels(pointsArray, material, isArtery) {
        pointsArray.forEach(points => {
          const curve = new THREE.CatmullRomCurve3(points);
          paths.push({ curve, isArtery });
          
          const tubeGeometry = new THREE.TubeGeometry(curve, 20, 0.4, 8, false);
          const tube = new THREE.Mesh(tubeGeometry, material);
          vessels.push(tube);
          scene.add(tube);
          
          const particleCount = 15;
          const particleGeom = new THREE.SphereGeometry(0.5, 8, 8);
          const pMat = new THREE.MeshBasicMaterial({
            color: isArtery ? 0xff5555 : 0x55aaff,
            transparent: true,
            opacity: 0.9
          });
          
          for(let i = 0; i < particleCount; i++) {
            const mesh = new THREE.Mesh(particleGeom, pMat);
            scene.add(mesh);
            bloodParticles.push({
              mesh: mesh,
              curve: curve,
              offset: i / particleCount,
              isArtery: isArtery
            });
          }
        });
      }
      
      buildVessels(arteryPaths, arteryMat, true);
      buildVessels(veinPaths, veinMat, false);
      buildVessels(pulmArteryPaths, veinMat, false);
      buildVessels(pulmVeinPaths, arteryMat, true);
    }
    
    function addEventListeners() {
      const views = ['global', 'heart', 'systemic', 'pulmonary'];
      views.forEach(v => {
        document.getElementById(`btn-${v}`).addEventListener('click', (e) => {
          document.querySelectorAll('.control-panel .btn-group:first-child .glass-btn').forEach(b => b.classList.remove('active'));
          e.target.classList.add('active');
          switchView(v);
        });
      });
      
      const speeds = [0.5, 1, 1.5, 2];
      speeds.forEach(s => {
        document.getElementById(`btn-speed-${s.toString().replace('.','')}`).addEventListener('click', (e) => {
          document.querySelectorAll('.btn-group-row .glass-btn').forEach(b => b.classList.remove('active'));
          e.target.classList.add('active');
          setSpeed(s);
        });
      });
      
      document.getElementById('btn-layers').addEventListener('click', (e) => {
        showHumanShell = !showHumanShell;
        e.target.classList.toggle('active', showHumanShell);
        e.target.textContent = `全息人体外壳: ${showHumanShell ? '开' : '关'}`;
        humanBodyGroup.children.forEach(child => {
            gsap.to(child.material, { opacity: showHumanShell ? 0.15 : 0, duration: 1 });
        });
        showSpeech(`已${showHumanShell ? '开启' : '隐藏'}全息人体外壳`);
      });
      
      document.getElementById('btn-pathology').addEventListener('click', (e) => {
        pathologyMode = !pathologyMode;
        e.target.classList.toggle('active', pathologyMode);
        e.target.textContent = `病理学对比: ${pathologyMode ? '开' : '关'}`;
        
        if (pathologyMode) {
          heartModel.material.color.set(0x882222);
          heartModel.material.emissive.set(0x330000);
          showSpeech('已开启病理对比：当前展示心肌缺血模拟状态。');
          setSpeed(currentSpeed * 0.7);
          document.getElementById('oxygen-sat').textContent = '92% (偏低)';
        } else {
          heartModel.material.color.set(COLOR_ARTERY);
          heartModel.material.emissive.set(0x550000);
          showSpeech('已恢复健康心脏全息模型。');
          setSpeed(currentSpeed / 0.7);
          document.getElementById('oxygen-sat').textContent = '98%';
        }
      });
      
      // 返回经典模式
      document.getElementById('btn-back').addEventListener('click', () => {
        gsap.to(document.body, {
          opacity: 0,
          duration: 0.8,
          onComplete: () => {
            window.location.href = 'index.html';
          }
        });
      });
      
      document.querySelectorAll('.exercise-level').forEach(level => {
        gsap.to(document.body, {
          opacity: 0,
          duration: 0.8,
          onComplete: () => {
            window.location.href = 'index.html';
          }
        });
      });
      
      document.querySelectorAll('.exercise-level').forEach(level => {
        gsap.to(document.body, {
          opacity: 0,
          duration: 0.8,
          onComplete: () => {
            window.location.href = 'index.html';
          }
        });
      });
      
      document.querySelectorAll('.exercise-level').forEach(level => {
        level.addEventListener('click', () => {
          document.querySelectorAll('.exercise-level').forEach(l => l.classList.remove('active'));
          level.classList.add('active');
          exerciseLevel = parseInt(level.dataset.level);
          updateExerciseState();
        });
      });
      
      window.addEventListener('resize', () => {
        camera.aspect = window.innerWidth / window.innerHeight;
        camera.updateProjectionMatrix();
        renderer.setSize(window.innerWidth, window.innerHeight);
        if(composer) composer.setSize(window.innerWidth, window.innerHeight);
      });
    }
    
    function switchView(view) {
      currentView = view;
      let targetPos = new THREE.Vector3(0, 10, 80);
      let lookAt = new THREE.Vector3(0, 5, 0);
      let msg = "";
      
      switch(view) {
        case 'global':
          targetPos.set(0, 10, 80);
          msg = "全身循环视图：红色为富氧血，蓝色为缺氧血。";
          break;
        case 'heart':
          targetPos.set(1.5, 15, 20);
          lookAt.set(1.5, 15, 2);
          msg = "心脏特写：心脏是血液循环的动力泵。";
          break;
        case 'systemic':
          targetPos.set(-20, 10, 50);
          msg = "体循环：负责将氧气输送至全身各处。";
          break;
        case 'pulmonary':
          targetPos.set(0, 25, 30);
          lookAt.set(0, 15, 0);
          msg = "肺循环：在肺部完成气体交换，排出二氧化碳。";
          break;
      }
      
      gsap.to(camera.position, { duration: 1.5, x: targetPos.x, y: targetPos.y, z: targetPos.z, ease: 'power3.inOut' });
      gsap.to(controls.target, { duration: 1.5, x: lookAt.x, y: lookAt.y, z: lookAt.z, ease: 'power3.inOut' });
      showSpeech(msg);
    }
    
    function setSpeed(s) {
      currentSpeed = s;
      document.getElementById('circulation-time').textContent = `${Math.round(s * 100)}%`;
    }
    
    function updateExerciseState() {
      let hr = 75;
      let sp = 1;
      let labels = ['静息', '轻度运动', '中度运动', '高强度运动'];
      
      switch(exerciseLevel) {
        case 0: hr = 75; sp = 1; break;
        case 1: hr = 100; sp = 1.3; break;
        case 2: hr = 130; sp = 1.6; break;
        case 3: hr = 160; sp = 2.2; break;
      }
      
      document.getElementById('heart-rate').textContent = `${hr} bpm`;
      setSpeed(sp);
      showSpeech(`当前状态：${labels[exerciseLevel]}。心率升至 ${hr} bpm。`);
    }
    
    function showSpeech(text) {
      const bubble = document.getElementById('speech-bubble');
      bubble.textContent = text;
      bubble.classList.add('show');
      
      speechUtterance.text = text;
      speechSynth.cancel();
      speechSynth.speak(speechUtterance);
      
      if(window.speechTimer) clearTimeout(window.speechTimer);
      window.speechTimer = setTimeout(() => {
        bubble.classList.remove('show');
      }, 5000);
    }
    
    function playIntro() {
      showSpeech("欢迎进入医疗科幻AR教学系统。正在扫描人体血液循环网络...");
      gsap.from(humanBodyGroup.position, {y: -50, duration: 2, ease: "power2.out"});
    }
    
    function animate() {
      requestAnimationFrame(animate);
      controls.update();
      
      const time = Date.now() * 0.001;
      const beatRate = currentSpeed * 5; 
      const scale = 1 + 0.08 * Math.sin(time * beatRate);
      heartModel.scale.set(scale, scale, scale);
      
      bloodParticles.forEach(p => {
        p.offset += 0.002 * currentSpeed;
        if (p.offset > 1) p.offset = 0;
        const pos = p.curve.getPointAt(p.offset);
        p.mesh.position.copy(pos);
      });
      
      if(currentView === 'global') {
        scene.rotation.y = Math.sin(time * 0.1) * 0.1;
      } else {
        scene.rotation.y = THREE.MathUtils.lerp(scene.rotation.y, 0, 0.05);
      }
      
      if(composer) {
          composer.render();
      } else {
          renderer.render(scene, camera);
      }
    }
    
    init();
  </script>
</body>
</html>