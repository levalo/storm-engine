int g_LocLngFileID = -1;

object objLandInterface;
object objFastReloadTable;
object objTownStateTable;
int g_intRetVal;

bool bDisableFastReload = false;

#define	BLI_UPDATE_PERIOD 400
// LEO: ===== настройки баров здоровья над врагами (state_bars) =====
// Макс. одновременных баров (на плотной палубе их много). Движковый массив = 128, больше нельзя (клампится).
#define	LAND_ENEMY_BARS_MAX 32
// Размер баров (1.0 = как было; больше = крупнее). Кламп в движке 0.3..5.0.
#define	LAND_ENEMY_BARS_SCALE 4.0
// Дальность видимости баров в метрах (дальше — не рисуются). Кламп 2..200.
#define	LAND_ENEMY_BARS_DIST 20.0
// Порог затухания: доля дальности, с которой бар начинает гаснуть (0.8 = с 80% дальности). Кламп 0.1..1.0.
#define	LAND_ENEMY_BARS_FADE 0.8
#define	LAND_ENEMY_BARS_TEX "LocEfx\state_bars.tga" // LEO: текстура баров над врагами (путь — в скрипт, не хардкод в движке)
#define	LAND_ENEMY_BARS_FILL_START 0.0 // LEO: доля ширины бара — начало заливки HP/энергии (подгон под текстуру)
#define	LAND_ENEMY_BARS_FILL_END   1.0 // LEO: конец заливки (0..1 = край-в-край; старая текстура требовала 0.03..0.97)
// LEO: догоняющая («призрачная») шкала урона HP-бара — при ударе теряемый кусок белеет и быстро/плавно стекает до текущего HP
#define	LAND_ENEMY_BARS_GHOST 1          // 1 вкл / 0 выкл
#define	LAND_ENEMY_BARS_GHOST_SPEED 7.0  // скорость стекания хвоста (больше = быстрее)
#define	LAND_ENEMY_BARS_GHOST_HOLD 0.12  // задержка перед стеканием, сек
// LEO: цвет/прозрачность хвоста задаётся локальной переменной landGhostCol ниже (argb нельзя в #define — Storm не парсит функцию в макросе)
// LEO: ===== ИКОНКИ БОЕВЫХ ЭФФЕКТОВ над баром персонажа =====
// Ряд по центру НАД баром, показываются ВСЕ активные эффекты разом. Заменили 3D-квестмарки: те делили с
// квестами один атрибут (перебивали звезду командира в стане) и показывали строго один значок.
// Размер считается от высоты бара, поэтому иконки едут за ползунком размера баров. Опция - EnabledFXMarks.
// Путь атласа пишем КАК ФАЙЛ НА ДИСКЕ: движок сперва ищет <имя>.tx, не найдя - грузит сырой файл через
// D3DX, поэтому .dds подхватывается без конвертации. Клетки 64х64, слева направо.
#define	LAND_EFXICON_TEX "BATTLE_INTERFACE\WeaponEffects.dds"
#define	LAND_EFXICON_PERROW 4       // клеток в строке атласа (текстура 256х256 -> 4)
#define	LAND_EFXICON_SIZE 1.2       // размер иконки в долях ВЫСОТЫ бара (1.0 = вровень с баром). Кламп 0.1..6
#define	LAND_EFXICON_GAP 0.15       // зазор между иконками в долях иконки. Кламп 0..4
#define	LAND_EFXICON_RISE 0.35      // подъём ряда над баром в долях высоты бара. Кламп -4..8
#define	LAND_EFXICON_TIMER 1.0      // масштаб шрифта таймера над иконкой; 0 = без таймеров. Кламп 0..4
// Список эффектов и цвет таймера — переменными в LandEffectIcons_ApplyLive: Storm не парсит в #define ни
// запятые внутри строки, ни вызов argb().
// LEO: ===== настройки всплывающих чисел урона над персонажами =====
// Размер шрифта (было 0.8; больше = крупнее). Кламп 0.2..8.0.
#define	LAND_DMGTEXT_SCALE 1.0
// Дальность видимости от КАМЕРЫ в метрах (было 10 — потому при отдалении камеры числа пропадали). Кламп 2..200.
#define	LAND_DMGTEXT_DIST 30.0
// Скорость всплытия вверх (было 0.2). Кламп 0..5.
#define	LAND_DMGTEXT_RISE 0.3
// Скорость затухания (было 0.4; меньше = висят дольше). Кламп 0.05..5.
#define	LAND_DMGTEXT_FADE 0.4
// LEO: сухопутный радар/миникарта (этап 1) — тюнинги
#define	LAND_RADAR_SHAPE 0     // 0 = квадрат, 1 = круг
#define	LAND_RADAR_ROTATE 1    // 1 = вращать карту по компасу (направлению ГГ), 0 = север вверху
#define	LAND_RADAR_INVERT 0    // 1 = инвертировать направление вращения (если карта крутится зеркально)
#define	LAND_RADAR_RADIUS 210.0 // радиус/полуразмер радара, пиксели
#define	LAND_RADAR_RANGE 60.0   // мировая дальность охвата (в радиус), метры
#define	LAND_RADAR_MARGIN 24.0  // отступ от правого/нижнего края экрана, пиксели
// LEO: этап 2 — категории блипов (chr.radarcat), движок мапит в цвет (горожанин=белый, патруль=оранж, мушкетёр=красный, союзник=зелёный)
#define	RADARCAT_CITIZEN 0 // жители - белый
#define	RADARCAT_PATROL  1 // патруль - оранжевый
#define	RADARCAT_MUSKET  2 // мушкетёры - красный
#define	RADARCAT_ALLY    3
#define	RADARCAT_SKELETON 4 // скелет — розовый
#define	RADARCAT_QUEST    5 // носит квестмарку — фиолетовый
#define	RADARCAT_COMBAT_ALLY  6 // абордаж/штурм форта: свой — светло-синий
#define	RADARCAT_COMBAT_ENEMY 7 // абордаж/штурм форта: враг — светло-красный
#define	LAND_RADAR_INSIDE_CLIP 2.5 // высота отсечения потолка/окружения над ногами ГГ (метры) для интерьеров
#define	LAND_RADAR_RANGE_INSIDE 10.0 // мировая дальность радара в интерьерах (м) — ближе зум, чем на улице
#define	LAND_RADAR_MAP_RES 2048    // разрешение карты-текстуры локации (256..4096): больше = чётче, дороже
#define	LAND_RADAR_CATMASK_DEF 511 // этап 3: биты 0-8 (radarcat 0-7 + мёртвые 8) — все группы блипов включены
#define	LAND_RADAR_POIMASK_DEF 7   // этап 3: биты 0-2 (предметы/сундуки/травка) — все включены
#define	LAND_RADAR_BLIP_DEF 1.0    // этап 3: множитель размера блипов (0.2..5.0)
// LEO: пути текстур иконок радара (в скрипт, не хардкод в движке); пусто = рисовать примитивом
#define	LAND_RADAR_TEX_ITEM  ""                          // предмет (сейчас примитив-ромб)
#define	LAND_RADAR_TEX_CHEST "INTERFACES\BoxImage.dds"   // сундук
#define	LAND_RADAR_TEX_ALLY  ""                          // союзник (сейчас примитив)
#define	LAND_RADAR_TEX_DOORS "" // двери/переходы — примитивы (кольцо/крестик), текстуру не грузим
#define	LAND_RADAR_TEX_FRAME_CIRCLE "INTERFACES\Radar_Circle.dds" // обрамление круглого радара (статичное)
#define	LAND_RADAR_TEX_FRAME_SQUARE "INTERFACES\Radar_Qoob.dds"   // обрамление квадратного радара (статичное)
#define	LAND_RADAR_FRAME_SCALE 1.16                                // масштаб рамки относительно радиуса (полуразмер квада = радиус*scale)
// LEO: палитра блипов радара настраивается в LandRadar_SendColors() ниже (argb(a,r,g,b)) — Storm не умеет #define с функцией
#event_handler("evntBattleCommandSound","procBattleCommandSound");

bool bLandInterfaceStart = false;
bool dead = false;

void procBattleCommandSound()
{
	string comName = GetEventData();
	if(comName=="deactivate")
	{
		PlaySound("interface\ok.wav");
	}
	if(comName=="activate")
	{
		PlaySound("interface\ok.wav");
	}
	if(comName=="right" || comName=="left")
	{
		PlaySound("interface\ok.wav");
	}
}

void InitBattleLandInterface()
{
	if( IsEntity(&objLandInterface) ) {
		EndBattleLandInterface();
	}
	bLandInterfaceStart = false;
	SetEventHandler(EVENT_LOCATION_LOAD,"StartBattleLandInterface",0);
	SetEventHandler(EVENT_LOCATION_LOAD,"LandRadar_OnLocationLoad",0); // LEO: радар настраивается на КАЖДОЙ локации (не гейтится bLandInterfaceStart)
	SetEventHandler(EVENT_LOCATION_UNLOAD,"EndBattleLandInterface",0);
	// LEO: кино-режим (StartQuestMovie) вешает обновление интерфейса, поэтому периодический страховщик радара в катсцене не крутится.
	// Ловим сами события старта/конца кино и прячем/возвращаем миникарту мгновенно на границах.
	SetEventHandler("EventStartQuestMovie","LandRadar_OnQuestMovieStart",0);
	SetEventHandler("EndStartQuestMovie","LandRadar_OnQuestMovieEnd",0);
	LoadLIStates();
}

void BLI_EnableShow()
{
	SetLandInterfaceShow( sti(InterfaceStates.BattleShow.Command) );
	LandRadar_ReconcileVisibility(); // LEO: восстановить миникарту после диалога (шлёт корректный RadarEnabled && RadarVisible)
}

void BLI_DisableShow()
{
	ResetTimeScale();
	bYesBoardStatus=false;
	DeleteClass(&IBoardingStatus);
	DeleteAttribute(&IBoardingStatus,"");
	SetLandInterfaceShow(false);
	LandRadar_ReconcileVisibility(); // LEO: скрыть миникарту на время диалога
}

void SetLandInterfaceShow(bool commandosShow)
{
	SendMessage(&objLandInterface,"ll",MSG_BATTLE_LAND_SET_SHOW,commandosShow);
}

// LEO: хелпер — мушкетёр ли персонаж (по анимации модели или флагу isMusketer)
bool LandRadar_IsCharMusketeer(aref chr)
{
	if(CheckAttribute(chr, "model.animation"))
	{
		if(HasSubStr(chr.model.animation, "mushketer")) return true;
		if(HasSubStr(chr.model.animation, "Mushketer")) return true;
	}
	if(CheckAttribute(chr, "isMusketer")) return true;
	return false;
}

// LEO: хелпер — городская стража/патруль/солдат (по типу ИИ patrol/guardian или CityType soldier/fortPatrol).
// ВАЖНО: НЕ использовать chr_ai.type=="warrior" — этот тип у абордажников И спарринг-врагов тренировки тоже,
// он не отличает городского солдата (иначе абордаж/тренировка покрасились бы оранжевым/как патруль).
bool LandRadar_IsCharPatrol(aref chr)
{
	if(CheckAttribute(chr, "chr_ai.type"))
	{
		if(chr.chr_ai.type == "patrol") return true;
		if(chr.chr_ai.type == "guardian") return true;
	}
	if(CheckAttribute(chr, "CityType"))
	{
		if(chr.CityType == "soldier") return true;
		if(chr.CityType == "fortPatrol") return true;
	}
	return false;
}

// LEO: этап 2/3 радара — категория цвета блипа.
// Приоритет: ПАРТИЯ ГГ (зелёный, ВСЕГДА) -> ВРАГ (роль: мушкетёр красный / патруль оранжевый, иначе светло-красный)
//   -> в боевой сцене НЕ враг и не из партии = светло-синий союзник -> мирные ролевые цвета (скелет/квест/мушкетёр/патруль/горожанин).
int LandRadar_GetCharCat(aref chr)
{
	int idx = sti(chr.index);
	ref rch = GetCharacter(idx);
	// 1. ПАРТИЯ ГГ — всегда зелёная (ГГ, офицеры, компаньоны, команда/абордажники игрока). Выше боевого режима,
	//    поэтому ГГ и его абордажники на абордаже остаются зелёными, а не светло-синими.
	if(idx == GetMainCharacterIndex()) return RADARCAT_ALLY;
	if(IsOfficer(rch)) return RADARCAT_ALLY;
	if(IsCompanion(rch)) return RADARCAT_ALLY;
	// LEO: НЕ красить зелёным по группе player/player_own — иначе рядовая абордажная команда корабля (фантомы группы
	// LAI_GROUP_PLAYER) тоже зелёная. Зелёные = только ГГ + офицеры + компаньоны (именная партия, всегда и везде);
	// команда корабля попадёт в светло-синий союзник ниже (не враг + боевая сцена).
	// 1.5. СКЕЛЕТЫ — всегда розовые (выше боевой раскраски, как партия всегда зелёная). Иначе скелет-враг
	//      (кладбище/подземелье) красился боевым светло-красным и до своей категории не доходил.
	if(CheckAttribute(chr, "sex"))
	{
		if(chr.sex == "skeleton") return RADARCAT_SKELETON; // скелет — розовый, ВСЕГДА
	}
	// 2. ВРАГ ГГ — боевой цвет по роли (само-определяется по отношениям групп, без явного "режима боя":
	//    покрывает абордаж, штурм форта, бойню в городе, тренировку — везде, где персонаж враждебен ГГ).
	if(LAi_group_IsEnemy(chr, GetMainCharacter()))
	{
		if(LandRadar_IsCharMusketeer(chr)) return RADARCAT_MUSKET;   // мушкетёр — красный
		if(LandRadar_IsCharPatrol(chr)) return RADARCAT_PATROL;      // городской солдат/патруль — оранжевый
		return RADARCAT_COMBAT_ENEMY;                                // прочий враг — светло-красный
	}
	// 3. НЕ из партии и НЕ враг: в боевой сцене (абордаж/штурм форта/тревога) — светло-синий союзник.
	if(LAi_IsBoardingProcess()) return RADARCAT_COMBAT_ALLY;
	if(LAi_group_IsActivePlayerAlarm()) return RADARCAT_COMBAT_ALLY;
	// 4. Мирные ролевые цвета. (скелеты обработаны выше — всегда розовые)
	if(CheckAttribute(chr, "quest.questflag.model"))
	{
		if(chr.quest.questflag.model != "") return RADARCAT_QUEST; // квестмарка — фиолетовый
	}
	if(LandRadar_IsCharMusketeer(chr)) return RADARCAT_MUSKET; // мушкетёр — красный
	if(LandRadar_IsCharPatrol(chr)) return RADARCAT_PATROL;    // патруль/солдат — оранжевый
	return RADARCAT_CITIZEN; // горожанин — белый
}

// LEO: этап 2б радара — добавить сундук на радар, если он непустой (есть предметы или деньги)
void LandRadar_TryAddChest(aref loc, string locID, string boxName)
{
	if(!CheckAttribute(loc, boxName)) return;
	aref boxRef;
	makearef(boxRef, loc.(boxName));
	bool hasContent = false;
	if(GetChrItemQuantity(boxRef) > 0) hasContent = true; // число записей предметов (makearef→GetAttributesNum работает, в отл. от чтения значения)
	if(!hasContent)
	{
		if(CheckAttribute(boxRef, "money"))
		{
			if(sti(boxRef.money) > 0) hasContent = true;
		}
	}
	if(!hasContent) return;
	aref lr;
	if(!FindLocator(locID, boxName, &lr, true)) return;
	SendMessage(loadedLocation, "llff", MSG_LOCATION_RADARPOI_ADD, 1, makeFloat(lr.x), makeFloat(lr.z));
}

// LEO: радар — локация интерьер? ИНВЕРСИЯ: инсайд = всё, КРОМЕ явно уличных/открытых типов
// (тогда дом/таверна/магазин/верфь/каюта/склад/пещера и любой будущий интерьерный тип подхватятся сами).
// Список открытых типов — из всех Program/Locations/init. Если тип неизвестен → интерьер.
bool LandRadar_IsInside(aref loc)
{
	// кладбище: type="dungeon" как у склепов, НО оно открытое (улица) — отличаем по id
	if(CheckAttribute(loc, "id"))
	{
		if(HasSubStr(loc.id, "Graveyard")) return false;
		// LEO: ПЕРВАЯ локация штурма форта (берег у форта) — клон городской локации (без своих моделей), это улица;
		// бастионы/двор (Boarding_bastion*/Boarding_fortyard) — интерьеры, их не трогаем (тип fort_attack у всех).
		if(loc.id == "BOARDING_FORT") return false;
	}
	if(!CheckAttribute(loc, "type")) return false; // нет типа — считаем улицей (безопасно)
	string t = loc.type;
	if(t == "jungle") return false;
	if(t == "Jungle") return false;
	if(t == "seashore") return false;
	if(t == "town") return false;
	if(t == "port") return false;
	if(t == "mayak") return false;
	if(t == "fort") return false;
	if(t == "questisland") return false;
	if(t == "land") return false;
	if(t == "MountainPath") return false;
	if(t == "underwater") return false;
	if(t == "DeckWithReefs") return false;
	if(t == "deck_fight") return false;
	if(t == "Reefs_Chapter") return false;
	if(t == "LostShipsCity") return false;
	if(t == "arena") return false;
	if(t == "teno") return false;
	return true; // дом/таверна/магазин/верфь/каюта/склад/пещера/... = интерьер
}

// LEO: этап 2б радара — собрать наземные предметы и сундуки локации, переслать движку
void LandRadar_BuildPOI()
{
	int locIdx = FindLocation(pchar.location);
	if(locIdx < 0) return;
	aref loc;
	makearef(loc, Locations[locIdx]);
	if(!CheckAttribute(loc, "id")) return;
	string locID = loc.id;
	SendMessage(loadedLocation, "l", MSG_LOCATION_RADARPOI_CLEAR);
	aref lr;
	string nm;
	int i;
	// наземные рандом-предметы (активен, если RandItemType{i} != -1)
	for(i = 1; i < MAX_LOADED_RANDITEMS; i++)
	{
		nm = "RandItemType" + i;
		if(!CheckAttribute(loc, nm)) continue;
		if(sti(loc.(nm)) == -1) continue;
		if(!FindLocator(locID, "randitem" + i, &lr, true)) continue;
		SendMessage(loadedLocation, "llff", MSG_LOCATION_RADARPOI_ADD, 0, makeFloat(lr.x), makeFloat(lr.z));
	}
	// LEO: выложенные предметы (Items[] со startLocator/startLocation, видимые shown=="1"):
	//  - локаторы flower* = травка (LAi_CreateFlowers) -> ярко-зелёный (тип 2);
	//  - локаторы item* и прочие (вкл. квестовые, напр. камушек ростовщика) -> жёлтый (тип 0).
	//  randitem* пропускаем (уже выше отдельным циклом, иначе дубль блипа).
	int qi; string slc; int ptype;
	for(qi = 0; qi < ITEMS_QUANTITY; qi++)
	{
		if(!CheckAttribute(Items[qi], "shown")) continue;
		if(Items[qi].shown != "1") continue;
		if(!CheckAttribute(Items[qi], "startLocation")) continue;
		if(Items[qi].startLocation != locID) continue;
		if(!CheckAttribute(Items[qi], "startLocator")) continue;
		slc = Items[qi].startLocator;
		if(slc == "") continue;
		if(HasSubStr(slc, "randitem")) continue;
		if(!FindLocator(locID, slc, &lr, true)) continue;
		ptype = 0;
		if(HasSubStr(slc, "flower")) ptype = 2; // травка — ярко-зелёный
		SendMessage(loadedLocation, "llff", MSG_LOCATION_RADARPOI_ADD, ptype, makeFloat(lr.x), makeFloat(lr.z));
	}
	// сундуки: обычные box{i} и приватные private{i}
	for(i = 1; i < MAX_HANDLED_BOXES; i++)
	{
		LandRadar_TryAddChest(loc, locID, "box" + i);
		LandRadar_TryAddChest(loc, locID, "private" + i);
	}
	// LEO: двери/переходы (reload-локаторы) — закрыт=тип 3, открыт=тип 4.
	// chrCheckReload(loc, name) учитывает .disable + close_for_night(ночь) + open_for_day — реальная доступность входа.
	if(CheckAttribute(loc, "reload"))
	{
		aref rlroot;
		makearef(rlroot, loc.reload);
		int rn = GetAttributesNum(rlroot);
		aref re;
		string rname;
		int rt;
		for(i = 0; i < rn; i++)
		{
			re = GetAttributeN(rlroot, i);
			if(!CheckAttribute(re, "name")) continue;
			rname = re.name;
			if(rname == "") continue;
			if(!FindLocator(locID, rname, &lr, true)) continue;
			rt = 3; // закрытая дверь
			if(chrCheckReload(loc, rname)) rt = 4; // открытая
			SendMessage(loadedLocation, "llff", MSG_LOCATION_RADARPOI_ADD, rt, makeFloat(lr.x), makeFloat(lr.z));
		}
	}
}

void StartBattleLandInterface()
{
	if(bLandInterfaceStart)
	{
		return;
	}
	AltIntIcons = sti(InterfaceStates.AltIntIcons) == 1; // LEO: альт-иконки НЕЗАВИСИМЫ от выбора интерфейса — накладываются поверх любого (Круглый/Квадратный/POTC)
	bLandInterfaceStart = true;

	BLI_SetObjectData();
	BLI_SetMessageParameters();
	CreateEntity(&objLandInterface,"battle_land_interface");
	LayerAddObject(EXECUTE,&objLandInterface,-1);
	LayerAddObject(REALIZE,&objLandInterface,-1);

	SetEventHandler(EVENT_CHANGE_OFFICERS,"BLI_UpdateOfficers",0);
	SetEventHandler(EVENT_DIALOG_START,"BLI_DisableShow",0);
	SetEventHandler(EVENT_DIALOG_EXIT,"BLI_EnableShow",0);

	// LEO: катсцена гасит HUD в StartQuestMovie, но локация догружается ПОСЛЕ - и этот обработчик
	//   (EVENT_LOCATION_LOAD) поднимал интерфейс обратно. В прологе на Доминике это давало портрет,
	//   пояс предметов и надписи поверх чёрных полос кино-режима. Конец сцены вернёт HUD сам.
	if(dialogRun || questMovieProcess > 0) BLI_DisableShow();
	else BLI_EnableShow();

	SetEventHandler("evntBLI_Update","BLI_UpdateObjectData",0);
	SetEventHandler("BI_CommandEndChecking","BLI_CheckCommand",0);
	SetEventHandler("BI_LaunchCommand","BLI_ExecuteCommand",0);
	SetEventHandler("BI_SetPossibleCommands","BLI_SetPossibleCommands",0);
	SetEventHandler("evntFindDialogChar","procFindDialogChar",0);
	SetEventHandler("Location_CharacterEntryToLocator", "BLI_ChrEnterToLocation", 0);
	SetEventHandler("Location_CharacterExitFromLocator", "BLI_ChrExitFromLocation", 0);
	SetEventHandler("evntPerkAgainUsable","BLI_RefreshCommandMenu",0);
	SetEventHandler("Control Activation","LI_ProcessControlPress",0);

	Event("evntBLI_Update");
	Event("evntFindDialogChar");
	
	// LEO: настройки баров шлём ТОЛЬКО при живой локации. Интерфейс поднимают и вне её - сменой
	//   варианта интерфейса прямо в главном меню; там loadedLocation ещё не инициализирована.
	if(FindLoadedLocation() < 0) return;

	// LEO: бары над персонажами на суше — отдельный атрибут CharCapLandBars (отвязан от морского enabledshipmarks), чекбокс в окне «Надписи над персонажами»
	int bLandBars = 1;
	if (CheckAttribute(&InterfaceStates, "CharCapLandBars")) bLandBars = sti(InterfaceStates.CharCapLandBars);
	SendMessage(loadedLocation, "ll", MSG_LOCATION_VIEWSTATEBARS, bLandBars);
	SendMessage(loadedLocation, "ls", MSG_LOCATION_SETBARSTEX, LAND_ENEMY_BARS_TEX); // LEO: текстура баров (путь из скрипта, не хардкод движка)
	SendMessage(loadedLocation, "ll", MSG_LOCATION_SETBARSLIMIT, GetEnemyBarMax()); // LEO: лимит баров над врагами (слайдер CharCap, дефолт 32)
	SendMessage(loadedLocation, "lfff", MSG_LOCATION_SETBARSPARAMS, GetEnemyBarSize(), GetEnemyBarDist(), LAND_ENEMY_BARS_FADE); // LEO: размер/дальность (слайдеры CharCap) / затухание (#define)
	SendMessage(loadedLocation, "lff", MSG_LOCATION_SETBARSFILL, LAND_ENEMY_BARS_FILL_START, LAND_ENEMY_BARS_FILL_END); // LEO: доли заливки HP/энергии под текстуру
	int landGhostCol = argb(255, 255, 255, 255); // LEO: цвет/прозрачность хвоста догоняющей шкалы (альфа × затухание по дистанции); правь тут
	SendMessage(loadedLocation, "llffl", MSG_LOCATION_SETBARSGHOST, LAND_ENEMY_BARS_GHOST, LAND_ENEMY_BARS_GHOST_SPEED, LAND_ENEMY_BARS_GHOST_HOLD, landGhostCol); // LEO: догоняющая шкала урона (цвет хвоста — из скрипта)
	SendMessage(loadedLocation, "lffff", MSG_LOCATION_SETDMGTEXT, LAND_DMGTEXT_SCALE, LAND_DMGTEXT_DIST, LAND_DMGTEXT_RISE, LAND_DMGTEXT_FADE); // LEO: всплыв. числа урона
	LandEffectIcons_ApplyLive(); // LEO: иконки боевых эффектов над баром (опция EnabledFXMarks)
}

// LEO: отправка ВСЕХ параметров иконок в движок. Отдельной функцией, чтобы дёргать и при входе в локацию,
// и при переключении чекбокса «знаки эффектов» (EnabledFXMarks - та же опция, что гейтила старые
// 3D-квестмарки эффектов). От чекбокса баров не зависит: с баром делят только масштаб.
void LandEffectIcons_ApplyLive()
{
	if (!bLandInterfaceStart) return; // вне суши loadedLocation невалиден
	int iOn = 1;
	if (CheckAttribute(&InterfaceStates, "EnabledFXMarks")) iOn = sti(InterfaceStates.EnabledFXMarks);
	int colTimer = argb(255, 255, 255, 255); // альфа домножается на затухание бара по дистанции
	// i-е имя атрибута chr_ai = i-я клетка атласа. Значение атрибута - ОСТАТОК В СЕКУНДАХ, он же в таймер;
	// стак прибавляется к тому же атрибуту, поэтому таймер верен сам собой. Новый эффект = имя сюда
	// плюс клетка в текстуре, пересборка движка не нужна.
	string sEffAttrs = "swift,understun,Trauma,poison,blooding";
	// Выключено - шлём ПУСТОЙ список: движок тогда не опрашивает атрибуты и не заводит записи в массиве
	// баров (иначе они молча съедали слоты лимита CharCap).
	if (iOn == 0) sEffAttrs = "";
	SendMessage(loadedLocation, "llsslffffl", MSG_LOCATION_SETEFFICONS, iOn, LAND_EFXICON_TEX, sEffAttrs, LAND_EFXICON_PERROW, LAND_EFXICON_SIZE, LAND_EFXICON_GAP, LAND_EFXICON_RISE, LAND_EFXICON_TIMER, colTimer);
}

// LEO: палитра блипов радара (ARGB) — НАСТРАИВАЕТСЯ ТУТ. Storm не умеет #define с argb(), потому локальные int.
void LandRadar_SendColors()
{
	int colCitizen  = argb(255, 255, 255, 255); // горожанин — белый
	int colPatrol   = argb(255, 255, 128, 0);   // патруль/солдат — оранжевый
	int colMusket   = argb(255, 255, 32, 32);   // мушкетёр — красный
	int colAlly     = argb(255, 48, 224, 48);   // ГГ/союзник — зелёный
	int colSkeleton = argb(255, 255, 102, 204); // скелет — розовый
	int colQuest    = argb(255, 180, 76, 240);  // квестмарка — фиолетовый
	int colDead     = argb(255, 144, 144, 144); // мёртвый ОБЛУТАННЫЙ — серый
	int colDeadFresh = argb(255, 255, 255, 255);// мёртвый НЕ облутанный — белый
	int colItem     = argb(255, 255, 224, 64);  // предмет — жёлтый (фолбэк-примитив)
	int colChest    = argb(255, 200, 134, 30);  // сундук — золотой (фолбэк-примитив)
	int colFrame    = argb(96, 32, 40, 48);     // подложка рамки (фолбэк, если карта не построена)
	int colCombatAlly  = argb(255, 90, 170, 255); // абордаж/форт: свой — светло-синий
	int colCombatEnemy = argb(255, 255, 110, 110);// абордаж/форт: враг — светло-красный
	int colHerb        = argb(255, 102, 255, 51); // травка (flower-локаторы) — ярко-зелёный
	SendMessage(loadedLocation, "lllllllllllllll", MSG_LOCATION_SETRADARCOLORS, colCitizen, colPatrol, colMusket, colAlly, colSkeleton, colQuest, colDead, colDeadFresh, colItem, colChest, colFrame, colCombatAlly, colCombatEnemy, colHerb);
}

// LEO: настройка радара на КАЖДОЙ загрузке локации (отдельный хук EVENT_LOCATION_LOAD, НЕ гейтится bLandInterfaceStart —
// иначе при переходе улица->таверна флаг инсайда/POI/дальность не обновлялись и интерьер оставался в уличном режиме)
// LEO этап 3: показывать ли группу на радаре. Флаг InterfaceStates.RadarShow<Name> (1/0); по умолчанию 1 (показывать).
// Отдельные флаги вместо битмаски — Storm не умеет битовые операции, маску собираем арифметикой ниже.
int LandRadar_GetShow(string name)
{
	string a = "RadarShow" + name;
	if (!CheckAttribute(&InterfaceStates, a)) return 1;
	return sti(InterfaceStates.(a));
}

// LEO этап 3: фильтр групп/POI + размер блипов. Маски собираем из отдельных флагов RadarShow* (степени двойки,
// строго как биты в движке: location.cpp catMask citizen1..dead256, poiMask item1/chest2/herb4).
void LandRadar_SendFilter()
{
	if (!bLandInterfaceStart) return; // окно настроек бывает вне локации (главное меню/море) — loadedLocation там не инициализирован; bLandInterfaceStart безопасен
	int cm = 0;
	if (LandRadar_GetShow("Citizen"))     cm = cm + 1;
	if (LandRadar_GetShow("Patrol"))      cm = cm + 2;
	if (LandRadar_GetShow("Musket"))      cm = cm + 4;
	if (LandRadar_GetShow("Ally"))        cm = cm + 8;
	if (LandRadar_GetShow("Skeleton"))    cm = cm + 16;
	if (LandRadar_GetShow("Quest"))       cm = cm + 32;
	if (LandRadar_GetShow("CombatAlly"))  cm = cm + 64;
	if (LandRadar_GetShow("CombatEnemy")) cm = cm + 128;
	if (LandRadar_GetShow("Dead"))        cm = cm + 256;
	int pm = 0;
	if (LandRadar_GetShow("Item"))  pm = pm + 1;
	if (LandRadar_GetShow("Chest")) pm = pm + 2;
	if (LandRadar_GetShow("Herb"))  pm = pm + 4;
	if (LandRadar_GetShow("Doors")) pm = pm + 8; // двери/переходы (POI-типы 3/4)
	if (!CheckAttribute(&InterfaceStates, "RadarBlipScale")) InterfaceStates.RadarBlipScale = LAND_RADAR_BLIP_DEF;
	SendMessage(loadedLocation, "lllf", MSG_LOCATION_SETRADARFILTER, cm, pm, stf(InterfaceStates.RadarBlipScale));
}

// LEO Этап 3: параметры радара (форма/вращение/радиус) — перенесены из #define в InterfaceStates, чтобы ими рулило окно настроек.
// Деф из #define, если атрибут не задан. Гейт bLandInterfaceStart (вне локации loadedLocation не инициализирован).
void LandRadar_SendParams()
{
	if (!bLandInterfaceStart) return;
	int sh = LAND_RADAR_SHAPE;  if (CheckAttribute(&InterfaceStates, "RadarShape"))  sh = sti(InterfaceStates.RadarShape);
	int ro = LAND_RADAR_ROTATE; if (CheckAttribute(&InterfaceStates, "RadarRotate")) ro = sti(InterfaceStates.RadarRotate);
	float rd = LAND_RADAR_RADIUS; if (CheckAttribute(&InterfaceStates, "RadarRadius")) rd = stf(InterfaceStates.RadarRadius);
	SendMessage(loadedLocation, "llllfff", MSG_LOCATION_SETRADARPARAMS, sh, ro, LAND_RADAR_INVERT, rd, stf(InterfaceStates.RadarRange), LAND_RADAR_MARGIN);
}

// LEO Этап 3: качество карты-текстуры (разрешение) — из InterfaceStates.RadarMapRes (деф #define); дорого (ре-рендер карты).
void LandRadar_ApplyQuality()
{
	if (!bLandInterfaceStart) return;
	int res = LAND_RADAR_MAP_RES; if (CheckAttribute(&InterfaceStates, "RadarMapRes")) res = sti(InterfaceStates.RadarMapRes);
	SendMessage(loadedLocation, "ll", MSG_LOCATION_SETRADARQUALITY, res);
}

// LEO: живое переключение баров над персонажами на суше (чекбокс «Бары над персонажами» в окне CharCap).
// VIEWSTATEBARS просто пишет bDrawBars в движке, DrawEnemyBars читает каждый кадр → переключается мгновенно.
void LandBars_ApplyLive()
{
	if (!bLandInterfaceStart) return; // вне суши loadedLocation невалиден
	int v = 1;
	if (CheckAttribute(&InterfaceStates, "CharCapLandBars")) v = sti(InterfaceStates.CharCapLandBars);
	SendMessage(loadedLocation, "ll", MSG_LOCATION_VIEWSTATEBARS, v);
}

// LEO: живое пере-применение размера/дальности/лимита баров над врагами (слайдеры в окне CharCap).
// Те же сообщения, что и в StartBattleLandInterface — движок принимает их в рантайме, бары меняются мгновенно.
void LandBars_ApplyParamsLive()
{
	if (!bLandInterfaceStart) return; // вне суши loadedLocation невалиден
	SendMessage(loadedLocation, "ll", MSG_LOCATION_SETBARSLIMIT, GetEnemyBarMax());
	SendMessage(loadedLocation, "lfff", MSG_LOCATION_SETBARSPARAMS, GetEnemyBarSize(), GetEnemyBarDist(), LAND_ENEMY_BARS_FADE);
}

// LEO Этап 3: режим интерьер/улица + дальность интерьера (RadarRangeInside) — сам определяет inside текущей локации.
void LandRadar_SendInside()
{
	if (!bLandInterfaceStart) return;
	int li = FindLocation(pchar.location);
	int bIn = 0;
	if (li >= 0)
	{
		aref l;
		makearef(l, Locations[li]);
		if (LandRadar_IsInside(l)) bIn = 1;
	}
	SendMessage(loadedLocation, "llff", MSG_LOCATION_SETRADARINSIDE, bIn, LAND_RADAR_INSIDE_CLIP, stf(InterfaceStates.RadarRangeInside));
}

// LEO: скрывать ли миникарту-радар прямо сейчас — во время диалога, катсцены или полноэкранного интерфейса.
bool LandRadar_ShouldHide()
{
	if (dialogRun) return true;                       // открыт диалог (в т.ч. костёр рассказчиков — обычный диалог)
	// LEO: идёт квест-кинематик (StartQuestMovie -> letterbox-рамка WideScreen). Самый надёжный признак скриптовой катсцены -
	// счётчик questMovieProcess > 0 держится всю сцену, даже если внутри игроку временно вернули "player"-тип (напр. Проклятый идол).
	if (questMovieProcess > 0) return true;
	// LEO: доп. детектор — игрок потерял управление (LAi_SetActorType(pchar) сменил тип с "player" на "actor"); ловит сценки без кино-режима.
	if (CheckAttribute(pchar, "chr_ai.type") && pchar.chr_ai.type != "player") return true;
	if (LocCamera_GetCurState() != -1) return true;   // идёт скриптовая кинокамера (катсцена: пан/облёт/фикс на герое)
	if (CheckAttribute(&InterfaceStates, "Launched")) // letterbox-рамка катсцены / полноэкранный интерфейс
	{
		if (sti(InterfaceStates.Launched) != 0) return true;
	}
	return false;
}

// LEO: согласовать видимость радара с желаемым состоянием — шлём SETRADARON только при ИЗМЕНЕНИИ (не спамим движок).
// Желаемое = фича вкл (RadarEnabled) И карта вкл хоткеем P (RadarVisible) И не идёт диалог/катсцена (ShouldHide).
// Зовётся мгновенно на старт/конец диалога (BLI_Disable/EnableShow) и периодически (~400мс, BLI_UpdateObjectData) — для катсцен.
void LandRadar_ReconcileVisibility()
{
	if (!bLandInterfaceStart) return;
	// Gregg: состояния радара заводит LoadLIStates, а сюда можно попасть раньше - через
	// BLI_EnableShow на границе диалога/катсцены при ещё не догруженной локации.
	// Без гварда это два RUNTIME ERROR (missed attribute: radarvisible) на каждый заход.
	if (!CheckAttribute(&InterfaceStates, "RadarEnabled")) return;
	if (!CheckAttribute(&InterfaceStates, "RadarVisible")) return;
	int desired = 0;
	if (sti(InterfaceStates.RadarEnabled) == 1)
	{
		if (sti(InterfaceStates.RadarVisible) == 1)
		{
			if (!LandRadar_ShouldHide()) desired = 1;
		}
	}
	int shown = -1;
	if (CheckAttribute(&InterfaceStates, "RadarShownNow")) shown = sti(InterfaceStates.RadarShownNow);
	if (desired != shown)
	{
		SendMessage(loadedLocation, "ll", MSG_LOCATION_SETRADARON, desired);
		InterfaceStates.RadarShownNow = desired;
	}
}

// LEO: старт кино-режима — мгновенно прячем миникарту (страховщик в катсцене не крутится)
void LandRadar_OnQuestMovieStart()
{
	if (!bLandInterfaceStart) return;
	SendMessage(loadedLocation, "ll", MSG_LOCATION_SETRADARON, 0);
	InterfaceStates.RadarShownNow = 0;
}

// LEO: конец кино-режима — согласуем видимость на СЛЕДУЮЩЕМ кадре (на момент события questMovieProcess ещё не декрементнут)
void LandRadar_OnQuestMovieEnd()
{
	SetEventHandler("frame","LandRadar_ReconcileByFrameEvent",0);
}

void LandRadar_ReconcileByFrameEvent()
{
	DelEventHandler("frame","LandRadar_ReconcileByFrameEvent");
	LandRadar_ReconcileVisibility();
}

void LandRadar_OnLocationLoad()
{
	if (!CheckAttribute(&InterfaceStates, "RadarEnabled")) InterfaceStates.RadarEnabled = 0; // мастер-фича (чекбокс в настройках)
	if (!CheckAttribute(&InterfaceStates, "RadarVisible")) InterfaceStates.RadarVisible = 0; // видимость карты (хоткей P)
	if (!CheckAttribute(&InterfaceStates, "RadarRange")) InterfaceStates.RadarRange = LAND_RADAR_RANGE;                   // дальность улицы (меняется хоткеями Б/Ю)
	if (!CheckAttribute(&InterfaceStates, "RadarRangeInside")) InterfaceStates.RadarRangeInside = LAND_RADAR_RANGE_INSIDE; // дальность интерьера
	SendMessage(loadedLocation, "lssss", MSG_LOCATION_SETRADARTEX, LAND_RADAR_TEX_ITEM, LAND_RADAR_TEX_CHEST, LAND_RADAR_TEX_ALLY, LAND_RADAR_TEX_DOORS); // LEO: пути текстур иконок (двери/сундук) — движок грузит раз
	SendMessage(loadedLocation, "lssf", MSG_LOCATION_SETRADARFRAMETEX, LAND_RADAR_TEX_FRAME_CIRCLE, LAND_RADAR_TEX_FRAME_SQUARE, LAND_RADAR_FRAME_SCALE); // LEO: текстуры-обрамления радара (круг/квадрат) + масштаб — движок грузит раз
	LandRadar_ApplyQuality(); // разрешение карты-текстуры (качество, из RadarMapRes)
	LandRadar_SendColors(); // LEO: палитра блипов
	LandRadar_SendInside(); // интерьер → отсечь потолок + дальность интерьера (RadarRangeInside)
	LandRadar_SendParams(); // форма/вращение/радиус + дальность улицы (RadarRange)
	LandRadar_SendFilter(); // этап 3: фильтр групп/POI + размер блипов
	// LEO Этап 3: радар виден только если фича включена (чекбокс) И карта включена (хоткей P)
	int radarEff = 0;
	if (sti(InterfaceStates.RadarEnabled) == 1 && sti(InterfaceStates.RadarVisible) == 1) radarEff = 1;
	SendMessage(loadedLocation, "ll", MSG_LOCATION_SETRADARON, radarEff);
	InterfaceStates.RadarShownNow = radarEff; // LEO: синхрон кэша видимости для LandRadar_ReconcileVisibility (диалог/катсцена)
	LandRadar_BuildPOI(); // предметы/сундуки на радаре
}

// LEO: хоткеи Б/Ю (< >) — изменить дальность (зум) радара активной зоны (интерьер/улица); движок плавно лерпит к новому значению
void LandRadar_AdjustRange(float mult)
{
	if (!bLandInterfaceStart) return;
	int locIdx = FindLocation(pchar.location);
	if (locIdx < 0) return;
	aref loc;
	makearef(loc, Locations[locIdx]);
	if (LandRadar_IsInside(loc))
	{
		float ri = LAND_RADAR_RANGE_INSIDE;
		if (CheckAttribute(&InterfaceStates, "RadarRangeInside")) ri = stf(InterfaceStates.RadarRangeInside);
		ri = ri * mult;
		if (ri < 5.0) ri = 5.0;
		if (ri > 120.0) ri = 120.0;
		InterfaceStates.RadarRangeInside = ri;
	}
	else
	{
		float ro = LAND_RADAR_RANGE;
		if (CheckAttribute(&InterfaceStates, "RadarRange")) ro = stf(InterfaceStates.RadarRange);
		ro = ro * mult;
		if (ro < 20.0) ro = 20.0;
		if (ro > 300.0) ro = 300.0;
		InterfaceStates.RadarRange = ro;
	}
	LandRadar_OnLocationLoad(); // пере-отправить параметры с новой дальностью (движок долерпит плавно)
}

void BLI_SetFlags()
{
	int init = 0;
	if (CheckAttribute(&objLandInterface, "DoSetFlags")) init = sti(objLandInterface.DoSetFlags);
	trace("LandInterface DoSetFlags: " + init);
	init++;
	objLandInterface.DoSetFlags = init;
	if (init >= sti(Characters[GetMainCharacterIndex()].numcoastalindocks))
	{
		DeleteAttribute(&objLandInterface, "DoSetFlags");
		DelEventHandler("frame", "BLI_SetFlags");
	}
}
ref BLI_CheckCommand()
{
	string commandName = GetEventData();

	aref uiref;	makearef(uiref,objLandInterface.UserIcons);
	aref ar;
	int nq = GetAttributesNum(uiref);
	int i;

	bool bUsed = false;
	for(i=0; i<nq; i++)
	{
		ar = GetAttributeN(uiref,i);
		ar.enable = false;
	}
	g_intRetVal = BI_COMMODE_USER_ICONS;

	switch(commandName)
	{
		case "cancel":
			g_intRetVal = -1;
		break;
		case "BI_FastReload":
			bUsed = SetReloadIcons();
		break;
		case "BI_ItemsUse":
			bUsed = SetUsedPotionIcons();
		break;
		case "BI_UseFood":
			bool bEnableFood = true;
			if(bEnableFood)
			{
				bUsed = SetUsedFoodIcons();
			}
			else
			{
				g_intRetVal = 0;
			}
		break;
		case "BI_Smoke":
			bUsed = SetUsedSmokeIcons();
		break;
		case "BI_DialogStart":
			g_intRetVal = 0;
		break;
		case "BI_ItemsChange":
			g_intRetVal = 0;
		break;
		case "BI_TakeItem":
			g_intRetVal = 0;
		break;
		case "BI_PlaceItem":
			g_intRetVal = 0;
		break;
		case "BI_OutDoor":
			g_intRetVal = 0;
		break;
		case "BI_UseBox":
			g_intRetVal = 0;
		break;
		// boal
		case "BI_DeadBox":
			g_intRetVal = 0;
		break;
		case "BI_TalkSelf":
			g_intRetVal = 0;
		break;
		case "BI_Craft":
			g_intRetVal = 0;
		break;
		case "BI_ActivateRush":
			g_intRetVal = 0;
		break;
		case "BI_Exit_Deck": //boal
			g_intRetVal = 0;
		break;
	}
	return &g_intRetVal;
}

void BLI_ExecuteCommand()
{
	int		chrIdx = GetEventData();
	string	commName = GetEventData();
	int		targChrIdx = GetEventData();
	string	evntName = GetEventData();

	aref arFader;
	if( GetEntity(arFader,"fader") ) {return;}

	aref	uiref;
	int		curLocIdx;
	int		tmpi;

	if( commName=="cancel" || evntName=="cancel" ) {
		SendMessage(&objLandInterface,"ls",MSG_BATTLE_LAND_MAKE_COMMAND,"cancel");
		return;
	}

	switch(commName)
	{
	case "BI_FastReload":
		{
			curLocIdx = FindLoadedLocation();
			if(curLocIdx==-1) return;
			if( FindUserIcon(evntName,&uiref) )
			{
				string sTravelLocator = "";
				if(CheckAttribute(uiref,"locator")) {sTravelLocator=uiref.locator;}
				if(CheckAttribute(uiref,"location"))
				{
					if(CheckAttribute(loadedLocation,"islandId"))
					{
						if (loadedLocation.islandId == "Caiman")
						{
							DoQuestReloadToLocation(uiref.location, "reload", "reload1", "");
						}
						else PlayerFastTravel(curLocIdx, uiref.location, sTravelLocator);
					}

					else PlayerFastTravel(curLocIdx, uiref.location, sTravelLocator);
				}
			}
		}
	break;
	case "BI_ItemsUse":
		if( FindUserIcon(evntName,&uiref) )
		{
			if(CheckAttribute(uiref,"potion"))
			{
				if(CheckAttribute(PChar, "Arena.Mode"))
				{
					if (PChar.Arena.Mode == "Duel" || PChar.Arena.Mode == "Tournament") break;
				}
				aref arItm;
				if( Items_FindItem(uiref.potion,&arItm) >= 0 )
				{
					if( CheckAttribute(arItm,"potion") )
					{
						DoCharacterUsedItem(pchar,arItm.id);
					}
				}
			}
		}
	break;
	case "BI_UseFood":
		if( FindUserIcon(evntName,&uiref) )
		{
			if(CheckAttribute(uiref,"Food"))
			{
				if( Items_FindItem(uiref.Food,&arItm) >= 0 )
				{
					if( CheckAttribute(arItm,"Food") )
					{
						DoCharacterUsedFood(pchar,arItm.id);
					}
				}
			}
		}
	break;
	case "BI_Smoke":
		if( FindUserIcon(evntName,&uiref) )
		{
			if(CheckAttribute(uiref,"Smoke"))
			{
				if( Items_FindItem(uiref.Smoke,&arItm) >= 0 )
				{
					if( CheckAttribute(arItm,"Smoke") )
					{
						DoCharacterUsedSmoke(pchar,arItm.id);
					}
				}
			}
		}
	break;
	case "BI_DialogStart":
		tmpi = SendMessage(pchar,"ls",MSG_CHARACTER_EX_MSG,"FindDialogCharacter");
		if(tmpi>=0)	Event("dlgReady","l",tmpi);
	break;
	case "BI_ItemsChange":
		tmpi = SendMessage(pchar,"ls",MSG_CHARACTER_EX_MSG,"FindDialogCharacter");
		// LEO: && в Storm НЕ ленивый — при tmpi<0 старые условия звали GetCharacter(-1) (спам). Гвардим tmpi ДО GetCharacter.
		bool bItemDone = false;
		if(tmpi>=0)
		{
			if(isOfficerInShip(GetCharacter(tmpi), true)) { LaunchCharacterItemChange(GetCharacter(tmpi)); bItemDone = true; } // обмен с матросом
			else if(CheckAttribute(GetCharacter(tmpi), "IsCompanionClone")) { LaunchCharacterItemChange(GetCharacter(tmpi)); bItemDone = true; } // 1.2.4
		}
		if(!bItemDone)
		{
			// обмен с офицером всегда и везде (в абордаже нет диалога!)
			tmpi = LAi_FindNearestVisCharacter(GetMainCharacter(), 1);
			if(tmpi>0) { if(IsOfficer(GetCharacter(tmpi)) && IsCharacterPerkOn(pchar,"SharedExperience")) LaunchCharacterItemChange(GetCharacter(tmpi)); }
		}
	break;
	case "BI_TakeItem":
		Item_OnPickItem();
	break;
	case "BI_PlaceItem":
		Item_OnUseItem();
	break;
	case "BI_OutDoor":
		Event("Control Activation","s","ChrAction");
	break;
	case "BI_UseBox":
		OpenBoxProcedure();
	break;
	// boal
	case "BI_DeadBox":
		Dead_OpenBoxProcedure();
	break;
	case "BI_TalkSelf":
		DoQuestCheckDelay("TalkSelf_Start", 0.2);
	break;
	case "BI_Craft":
		pchar.questTemp.CraftType = "Blacksmith";
		LaunchCraftAll();
	break;
	case "BI_ActivateRush":
		ActivateCharacterPerk(pchar,"Rush");
	break;
	// boal
    case "BI_Exit_Deck":
        if (isShipInside(pchar.location) || CheckShipSituation_GenQuest())
        {
            Return2SeaAfterCabin();
        }
        else
        {
            int idxLoadLoc = FindLoadedLocation();
            if (idxLoadLoc != -1)
            {
	            UnloadLocation(&Locations[idxLoadLoc]);
            }
            wdmReloadToSea();
        }
    break;
	}
}

void EndBattleLandInterface()
{
	if(!bLandInterfaceStart) return;
	bLandInterfaceStart = false;

	DeleteAttribute( pchar, "boxname" );

	bYesBoardStatus=false;
	DeleteClass(&IBoardingStatus);
	DeleteAttribute(&IBoardingStatus,"");

	BLI_DisableShow();
	SendMessage(&objLandInterface,"l",MSG_BATTLE_LAND_END);

	DeleteClass(&objLandInterface);

	DelEventHandler(EVENT_CHANGE_OFFICERS,"BLI_UpdateOfficers");
	DelEventHandler(EVENT_DIALOG_START,"BLI_DisableShow");
	DelEventHandler(EVENT_DIALOG_EXIT,"BLI_EnableShow");
	DelEventHandler("evntBLI_Update","BLI_UpdateObjectData");
	DelEventHandler("BI_CommandEndChecking","BLI_CheckCommand");
	DelEventHandler("BI_LaunchCommand","BLI_ExecuteCommand");
	DelEventHandler("BI_SetPossibleCommands","BLI_SetPossibleCommands");
	DelEventHandler("evntFindDialogChar","procFindDialogChar");
	DelEventHandler("Location_CharacterEntryToLocator", "BLI_ChrEnterToLocation");
	DelEventHandler("Location_CharacterExitFromLocator", "BLI_ChrExitFromLocation");
	DelEventHandler("evntPerkAgainUsable","BLI_RefreshCommandMenu");
	DelEventHandler("Control Activation","LI_ProcessControlPress");

	//#20171218-01 Re-enable fast action for cabin enter during boarding
    if(CheckAttribute(&BattleInterface, "LAi_ActivateReload")) {
        Log_SetActiveAction("Reload");
    }
    else {
        Log_SetActiveAction("Nothing");
    }
}

// LEO: item-ID боеприпаса огнестрела -> picNum на LIST_ICON2 (сетка 8x8). 4-й ряд (0-инд. 3) = picNum 24-31.
int Cons_AmmoPicNum(string sAmmo)
{
	if(sAmmo == "grapeshot") return 25;          // картечь
	if(sAmmo == "cartridge") return 26;          // бумажный патрон
	if(sAmmo == "GunEchin") return 27;           // ежовый заряд
	if(sAmmo == "powder_pellet") return 28;      // петарда
	if(sAmmo == "grenade") return 29;            // граната
	if(sAmmo == "harpoon") return 30;            // стрела
	if(sAmmo == "shotgun_cartridge") return 31;  // револьверный картридж
	return 24;                                   // bullet (Пули) — дефолт
}

// LEO: тип расходника-«пороха» эквипнутого оружия (chr_ai.gunpowder) -> picNum на LIST_ICON2 (8x8).
// 3-й ряд: обычный порох=16, капсюли=17; гильзы 12 калибра=21. Data-driven: новый расходник = добавить ветку.
int Cons_PowderPicNum(string sGunpowder)
{
	if(sGunpowder == "GunCap_colt") return 17;  // капсюли (капсюльное оружие, напр. револьвер Кольта)
	if(sGunpowder == "12_gauge")    return 21;  // гильзы 12 калибра (дробовик)
	return 16;                                   // обычный порох (дефолт)
}
// LEO: item-id расходника-«пороха» для счётчика в HUD (gunpowder-поле оружия -> id товара в инвентаре)
string Cons_PowderItem(string sGunpowder)
{
	if(sGunpowder == "GunCap_colt") return "GunCap_colt";
	if(sGunpowder == "12_gauge")    return "12_gauge";
	return "GunPowder";                          // обычный порох
}

// LEO: построить иконки+счётчики HUD расходников в атрибутах objLandInterface (из BLI_SetObjectData и из живого поллинга
// при включении опции / смене боеприпаса). Два ряда по центру внизу. После вызова при живом обновлении нужен
// SendMessage(MSG_BATTLE_LAND_REFRESH_HUD), чтобы движок перечитал imageslist+textinfo.
// Нижний ряд (UseFood.dds 8x2): Фрукты,Хлеб,Сыр,Рыба,Мясо,Здоровяк,Старый докер,Бодрячок (picNum 4,0,1,2,3,5,6,7).
// Верхний ряд (8): [боеприпас(динам.), порох] + 6 зелий - всё на LIST_ICON2 (8x8), зелья шестым рядом.
void BLI_BuildConsumablesHUD()
{
	BLI_RemoveConsumablesHUD(); // LEO: чистый старт — снести старые иконки (важно при смене подопций, иначе отключённый ряд останется)
	float fHtRatio = stf(Render.screen_y) / screenscaling;
	string khFoodTex = "\battle_interface\UseFood.dds";
	if(AltIntIcons) khFoodTex = "\battle_interface\UseFood_Konshud.dds";
	string khIconTex = "\battle_interface\LIST_ICON2.dds";
	if(AltIntIcons) khIconTex = "\battle_interface\LIST_ICON2_Konshud.dds";
	int khBPic[8]; khBPic[0]=4; khBPic[1]=0; khBPic[2]=1; khBPic[3]=2; khBPic[4]=3; khBPic[5]=5; khBPic[6]=6; khBPic[7]=7;
	// LEO: зелья лежат в LIST_ICON2 (8x8) шестым рядом подряд - picNum 40..45. Раньше брались из
	//   LandCommands (16x4, 21..26); сдвинется ряд в атласе - меняются только эти шесть чисел.
	int khTPic[6]; khTPic[0]=40; khTPic[1]=41; khTPic[2]=42; khTPic[3]=43; khTPic[4]=44; khTPic[5]=45;
	// LEO: динамическая иконка боеприпаса огнестрела (чем заряжено эквипнутое оружие); порох — статичная (picNum 16)
	int khAmmoPic = Cons_AmmoPicNum(LAi_GetCharacterBulletType(pchar));
	objLandInterface.ConsAmmoPic = khAmmoPic; // запомнить для поллинга смены боеприпаса
	objLandInterface.ConsPowderPic = Cons_PowderPicNum(LAi_GetCharacterGunpowderType(pchar)); // LEO: для поллинга смены расходника-«пороха»
	// LEO: пользовательский масштаб HUD расходников (слайдер настроек, 0.5..2.0×); поля (khBott) НЕ масштабируем — HUD прижат к низу
	float khScale = 1.0;
	if(CheckAttribute(&InterfaceStates,"ConsumablesHUDScale")) khScale = stf(InterfaceStates.ConsumablesHUDScale);
	if(khScale < 0.5) khScale = 0.5;
	if(khScale > 2.0) khScale = 2.0;
	float khR = fHtRatio * khScale; // масштабированный ratio для РАЗМЕРОВ (иконки/зазоры/цифры)
	objLandInterface.ConsScaleApplied = khScale; // для live-поллинга смены масштаба
	int khW     = RecalculateHIcon(makeint(34 * khR)); // LEO: компактнее по горизонтали (было 40)
	int khH     = RecalculateVIcon(makeint(34 * khR));
	int khGap   = RecalculateHIcon(makeint(3 * khR));  // LEO: меньше зазор между иконками (было 8)
	int khBott  = RecalculateVIcon(makeint(14 * fHtRatio));
	int khCntH  = RecalculateVIcon(makeint(17 * khR)); // LEO: высота строки цифры — чтобы посадить её в НИЖНИЙ угол иконки
	int khRowGap= RecalculateVIcon(makeint(3 * khR));  // LEO: меньше зазор между рядами (было 16; цифры теперь НА иконке, отдельная строка не нужна)
	int khCx    = (sti(showWindow.left) + sti(showWindow.right)) / 2;
	int khBRowW = 8*khW + 7*khGap;
	int khBX0   = khCx - khBRowW/2;
	int khBIconY= sti(showWindow.bottom) - khBott - khH; // нижний ряд иконок
	int khTRowW = 8*khW + 7*khGap;
	int khTX0   = khCx - khTRowW/2;
	int khTIconY= khBIconY - khH - khRowGap;             // верхний ряд иконок — вплотную над нижним
	// LEO: цифры — в ЛЕВОМ НИЖНЕМ углу каждой иконки (наложение поверх), а не отдельной строкой сверху
	int khBCntY = khBIconY + khH - khCntH;
	int khTCntY = khTIconY + khH - khCntH;
	// LEO: подопции окна HUD (взаимоисключающие): noTop = выкл верхний ряд (зелья/патроны), noBottom = выкл нижний (еда/трубки)
	int khNoTop    = sti(InterfaceStates.ConsumablesNoTop);
	int khNoBottom = sti(InterfaceStates.ConsumablesNoBottom);
	if(khNoBottom == 1) { khTIconY = khBIconY; khTCntY = khBCntY; } // нижний выкл -> верхний ряд опускается на его место
	objLandInterface.ConsumablesCfg = khNoTop*2 + khNoBottom; // для поллинга смены подопций
	int khI; int khPic; int khCol; int khRow; string khUV; int khX; string khNm; string khCnt;
	// нижний ряд: еда + трубки (сетка 8x2) — только если не отключён
	for(khI=0; khI<8; khI++)
	{
		if(khNoBottom == 1) break; // нижний ряд отключён — не строим
		khPic = khBPic[khI];
		khCol = khPic % 8; khRow = khPic / 8;
		khUV = FloatToString(stf(khCol)/8.0,3)+","+FloatToString(stf(khRow)/2.0,3)+","+FloatToString(stf(khCol+1)/8.0,3)+","+FloatToString(stf(khRow+1)/2.0,3);
		khX = khBX0 + khI*(khW+khGap);
		khNm = "konsB"+khI;
		objLandInterface.imageslist.(khNm).texture = khFoodTex;
		objLandInterface.imageslist.(khNm).color = argb(255,128,128,128);
		objLandInterface.imageslist.(khNm).uv = khUV;
		objLandInterface.imageslist.(khNm).pos = ""+khX+","+khBIconY+","+(khX+khW)+","+(khBIconY+khH);
		khCnt = "konsBc"+khI;
		objLandInterface.textinfo.(khCnt).font = "interface_normal";
		objLandInterface.textinfo.(khCnt).scale = 1.0 * khR; // LEO: мельче — помещается в углу иконки
		objLandInterface.textinfo.(khCnt).color = argb(255,255,255,255);
		objLandInterface.textinfo.(khCnt).shadow = 1;
		objLandInterface.textinfo.(khCnt).align = "left"; // LEO: от левого края
		objLandInterface.textinfo.(khCnt).pos.x = khX + RecalculateHIcon(makeint(3 * khR)); // LEO: левый нижний угол иконки
		objLandInterface.textinfo.(khCnt).pos.y = khBCntY;
		objLandInterface.textinfo.(khCnt).refreshable = 1;
		objLandInterface.textinfo.(khCnt).text = "";
	}
	// верхний ряд (8): konsT0=боеприпас(динам.), konsT1=порох, konsT2..7=6 зелий — весь ряд на LIST_ICON2 8x8 — только если не отключён
	int khCols; int khRows; string khTex;
	for(khI=0; khI<8; khI++)
	{
		if(khNoTop == 1) break; // верхний ряд отключён — не строим
		if(khI < 2)
		{
			khTex = khIconTex; khCols = 8; khRows = 8;
			if(khI==0) khPic = khAmmoPic;   // боеприпас (динамический, чем заряжено оружие)
			else khPic = Cons_PowderPicNum(LAi_GetCharacterGunpowderType(pchar)); // LEO: расходник (порох/капсюли/гильзы) по оружию
		}
		else
		{
			khTex = khIconTex; khCols = 8; khRows = 8;
			khPic = khTPic[khI-2];          // зелья, шестой ряд атласа
		}
		khCol = khPic % khCols; khRow = khPic / khCols;
		khUV = FloatToString(stf(khCol)/stf(khCols),3)+","+FloatToString(stf(khRow)/stf(khRows),3)+","+FloatToString(stf(khCol+1)/stf(khCols),3)+","+FloatToString(stf(khRow+1)/stf(khRows),3);
		khX = khTX0 + khI*(khW+khGap);
		khNm = "konsT"+khI;
		objLandInterface.imageslist.(khNm).texture = khTex;
		objLandInterface.imageslist.(khNm).color = argb(255,128,128,128);
		objLandInterface.imageslist.(khNm).uv = khUV;
		objLandInterface.imageslist.(khNm).pos = ""+khX+","+khTIconY+","+(khX+khW)+","+(khTIconY+khH);
		khCnt = "konsTc"+khI;
		objLandInterface.textinfo.(khCnt).font = "interface_normal";
		objLandInterface.textinfo.(khCnt).scale = 1.0 * khR; // LEO: мельче — помещается в углу иконки
		objLandInterface.textinfo.(khCnt).color = argb(255,255,255,255);
		objLandInterface.textinfo.(khCnt).shadow = 1;
		objLandInterface.textinfo.(khCnt).align = "left"; // LEO: от левого края
		objLandInterface.textinfo.(khCnt).pos.x = khX + RecalculateHIcon(makeint(3 * khR)); // LEO: левый нижний угол иконки
		objLandInterface.textinfo.(khCnt).pos.y = khTCntY;
		objLandInterface.textinfo.(khCnt).refreshable = 1;
		objLandInterface.textinfo.(khCnt).text = "";
	}
}

// LEO: снести атрибуты HUD расходников (для живого ВЫКЛючения опции). После вызова — рефреш движка.
void BLI_RemoveConsumablesHUD()
{
	int khI;
	for(khI=0; khI<8; khI++)
	{
		DeleteAttribute(&objLandInterface, "imageslist.konsB"+khI);
		DeleteAttribute(&objLandInterface, "textinfo.konsBc"+khI);
	}
	for(khI=0; khI<8; khI++)
	{
		DeleteAttribute(&objLandInterface, "imageslist.konsT"+khI);
		DeleteAttribute(&objLandInterface, "textinfo.konsTc"+khI);
	}
}

void BLI_SetObjectData()
{
    //#20180714-01
    float fHtRatio = stf(Render.screen_y) / screenscaling;
    int fTmp, fTmp2;
	DeleteAttribute(&objLandInterface,"");

	objLandInterface.parameters.DoShowCommandos = InterfaceStates.BattleShow.Command;
	objLandInterface.data.Alarm = 0; // нет тревоги

	// персы вместе с нами
	aref ar;
	int i,cn;
	ref curCh;
	string attrName;
	//#20170318-20
	for(i=0; i<=MAX_NUM_FIGHTERS; i++)
	{
		cn = GetOfficersIndex(pchar,i);
		if(cn==-1) continue;
		curCh = GetCharacter(cn);
		attrName = "id"+i;
		makearef(ar,objLandInterface.data.icons.(attrName));
		SetCharacterIconData(cn,ar);
	}
	BLI_SetMessageParameters();
	// текстуры
	int idLngFile = LanguageOpenFile("commands_name.txt");
	if(AltIntIcons) objLandInterface.CommandTextures.list.t0.name = "battle_interface\LandCommands_Konshud.dds";
	else objLandInterface.CommandTextures.list.t0.name = "battle_interface\LandCommands.dds";
	objLandInterface.CommandTextures.list.t0.xsize = 16;
	objLandInterface.CommandTextures.list.t0.ysize = 4;

 	if(AltIntIcons) objLandInterface.CommandTextures.list.t1.name = "battle_interface\LandTarget_SLB_Konshud.dds";
 	else objLandInterface.CommandTextures.list.t1.name = "battle_interface\LandTarget_SLB.dds";
	objLandInterface.CommandTextures.list.t1.xsize = 16;
	objLandInterface.CommandTextures.list.t1.ysize = 2;

	if(AltIntIcons) objLandInterface.CommandTextures.list.t2.name = "battle_interface\Cancel_Konshud.dds";
	else objLandInterface.CommandTextures.list.t2.name = "battle_interface\Cancel.dds";
	objLandInterface.CommandTextures.list.t2.xsize = 2;
	objLandInterface.CommandTextures.list.t2.ysize = 1;
	if(AltIntIcons) objLandInterface.CommandTextures.list.t3.name = "battle_interface\UseFood_Konshud.dds";
	else objLandInterface.CommandTextures.list.t3.name = "battle_interface\UseFood.dds";
	objLandInterface.CommandTextures.list.t3.xsize = 8;
	objLandInterface.CommandTextures.list.t3.ysize = 2;
	// boal <--
	objLandInterface.CommandTextures.CommandTexNum = 0;
	//
	// цифровые таймеры активных перков (остаток действия - зелёным / откат - красным, рядом с иконками; на суше - "Берсерк")
	PerkTimers_CreateSlots(&objLandInterface, false);
	//
	// LEO: два слота с численностью команд над компактными полосками HP абордажа.
	// Создаём ЗДЕСЬ (до движкового fill на MSG_BATTLE_LAND_SET_SHOW), как PerkTimers_CreateSlots,
	// иначе движок не выделит рендер-записи и .text каждый кадр будет невидим.
	// Геометрия совпадает с DrawCharacterHP (LogInterface.c): left+16, width 90, my-bar bottom-140,
	// enemy-bar bottom-128. Текст PR_ALIGN_CENTER рисуется ПО ЦЕНТРУ pos -> центрируем по середине
	// полоски (left + width/2) и поднимаем над её верхним краем. refreshable=1: движок перечитывает
	// каждый кадр только .text; pos/color/font/scale заморожены на fill. fHtRatio уже объявлен выше.
	int brdBarW    = RecalculateHIcon(180);                         // вдвое шире
	int brdBarLeft = sti(showWindow.right) - RecalculateHIcon(makeint(43 * fHtRatio)) - brdBarW; // LEO: правый край баров = правый край лога опыта (одна вертикаль); синхронно с DrawCharacterHP (LogInterface.c)
	int brdCx      = brdBarLeft + brdBarW / 2;                      // центр баров — для центрирования цифр численности
	int brdMyTop   = sti(showWindow.top) + RecalculateVIcon(483);
	int brdEnTop   = sti(showWindow.top) + RecalculateVIcon(500);
	int brdLift    = RecalculateVIcon(11);

	objLandInterface.textinfo.BrdMyCrew.font        = "interface_normal";
	objLandInterface.textinfo.BrdMyCrew.scale       = 0.8 * fHtRatio;
	objLandInterface.textinfo.BrdMyCrew.color       = argb(255, 120, 230, 150); // зелёная (моя команда)
	objLandInterface.textinfo.BrdMyCrew.shadow      = 1;
	objLandInterface.textinfo.BrdMyCrew.refreshable = 1;
	objLandInterface.textinfo.BrdMyCrew.pos.x       = brdCx;
	objLandInterface.textinfo.BrdMyCrew.pos.y       = brdMyTop - brdLift; // зелёная — НАД своим баром
	objLandInterface.textinfo.BrdMyCrew.text        = "";

	objLandInterface.textinfo.BrdEnemyCrew.font        = "interface_normal";
	objLandInterface.textinfo.BrdEnemyCrew.scale       = 0.8 * fHtRatio;
	objLandInterface.textinfo.BrdEnemyCrew.color       = argb(255, 255, 110, 110); // красная (враг)
	objLandInterface.textinfo.BrdEnemyCrew.shadow      = 1;
	objLandInterface.textinfo.BrdEnemyCrew.refreshable = 1;
	objLandInterface.textinfo.BrdEnemyCrew.pos.x       = brdCx;
	objLandInterface.textinfo.BrdEnemyCrew.pos.y       = brdEnTop + RecalculateVIcon(9); // красная — ПОД своим баром
	objLandInterface.textinfo.BrdEnemyCrew.text        = "";
	//
	// LEO: ====== Дополнительный HUD расходников (опция ConsumablesHUD) ======
	// Построение вынесено в BLI_BuildConsumablesHUD() — чтобы строить/сносить НА ЛЕТУ при смене опции
	// (поллинг в BLI_UpdateObjectData + движковый рефреш MSG_BATTLE_LAND_REFRESH_HUD, без перезагрузки локации).
	// objLandInterface.ConsumablesBuilt = текущее состояние (0/1), по нему поллинг ловит изменение опции.
	objLandInterface.ConsumablesBuilt = 0;
	if(CheckAttribute(&InterfaceStates,"ConsumablesHUD") && sti(InterfaceStates.ConsumablesHUD)==1)
	{
		BLI_BuildConsumablesHUD();
		objLandInterface.ConsumablesBuilt = 1;
	}
	//
	DeleteAttribute(&objIconsNote,"");
	objIconsNote.1x0 = LanguageConvertString(idLngFile, "go_store");
	objIconsNote.1x1 = LanguageConvertString(idLngFile, "go_shipyard");
	objIconsNote.1x2 = LanguageConvertString(idLngFile, "go_tavern");
	objIconsNote.1x3 = LanguageConvertString(idLngFile, "go_usurer");
	objIconsNote.1x4 = LanguageConvertString(idLngFile, "go_residence");
	objIconsNote.1x5 = LanguageConvertString(idLngFile, "go_prison");
	objIconsNote.1x6 = LanguageConvertString(idLngFile, "go_church");
	objIconsNote.1x7 = LanguageConvertString(idLngFile, "go_fort");
	objIconsNote.1x8 = LanguageConvertString(idLngFile, "go_portman");
	objIconsNote.1x9 = LanguageConvertString(idLngFile, "go_brothel");
	objIconsNote.1x10 = LanguageConvertString(idLngFile, "go_port");
	objIconsNote.1x13 = LanguageConvertString(idLngFile, "go_townexit");
	objIconsNote.1x14 = LanguageConvertString(idLngFile, "go_storehouse");
	objIconsNote.1x15 = LanguageConvertString(idLngFile, "go_minehouse");
	objIconsNote.1x16 = LanguageConvertString(idLngFile, "go_planthouse");
	objIconsNote.1x17 = LanguageConvertString(idLngFile, "go_forthouse");
	objIconsNote.1x18 = LanguageConvertString(idLngFile, "go_graveyard");
	objIconsNote.1x19 = LanguageConvertString(idLngFile, "go_GWIK");
	objIconsNote.1x20 = LanguageConvertString(idLngFile, "go_Inquisition");
	objIconsNote.1x21 = LanguageConvertString(idLngFile, "go_Fernando");
	objIconsNote.1x22 = LanguageConvertString(idLngFile, "go_Apteka");
	// список команд
	objLandInterface.Commands.Cancel.enable		= false;
	objLandInterface.Commands.Cancel.picNum		= 1;
	objLandInterface.Commands.Cancel.selPicNum	= 0;
	objLandInterface.Commands.Cancel.texNum		= 2;
	objLandInterface.Commands.Cancel.event		= "Cancel";
	objLandInterface.Commands.Cancel.name		= "Cancel";
	objLandInterface.Commands.Cancel.note		= LanguageConvertString(idLngFile, "sea_cancel");

	objLandInterface.Commands.FastReload.enable		= true;
	objLandInterface.Commands.FastReload.picNum		= 27;
	objLandInterface.Commands.FastReload.selPicNum	= 11;
	objLandInterface.Commands.FastReload.texNum		= 1;
	objLandInterface.Commands.FastReload.event		= "BI_FastReload";
	objLandInterface.Commands.FastReload.note		= LanguageConvertString(idLngFile, "land_FastReload");

	objLandInterface.Commands.OutDoor.enable		= true;
	objLandInterface.Commands.OutDoor.picNum		= 28;
	objLandInterface.Commands.OutDoor.selPicNum		= 12;
	objLandInterface.Commands.OutDoor.texNum		= 1;
	objLandInterface.Commands.OutDoor.event			= "BI_OutDoor";
	objLandInterface.Commands.OutDoor.note			= LanguageConvertString(idLngFile, "land_OutDoor");

    objLandInterface.Commands.ItemsUse.enable		= true;
 	objLandInterface.Commands.ItemsUse.picNum		= 20;
	objLandInterface.Commands.ItemsUse.selPicNum		= 4;
	objLandInterface.Commands.ItemsUse.texNum		= 0;
	objLandInterface.Commands.ItemsUse.event		= "BI_ItemsUse";
	objLandInterface.Commands.ItemsUse.note			= LanguageConvertString(idLngFile, "land_ItemsUse");

    objLandInterface.Commands.UseFood.enable		= true;
 	objLandInterface.Commands.UseFood.picNum		= 20;
	objLandInterface.Commands.UseFood.selPicNum		= 4;
	objLandInterface.Commands.UseFood.texNum		= 0;
	objLandInterface.Commands.UseFood.event			= "BI_UseFood";
	objLandInterface.Commands.UseFood.note			= LanguageConvertString(idLngFile, "land_UseFood");

	objLandInterface.Commands.DialogStart.enable	= true;
 	objLandInterface.Commands.DialogStart.picNum		= 17;
	objLandInterface.Commands.DialogStart.selPicNum		= 1;
	objLandInterface.Commands.DialogStart.texNum		= 0;
	objLandInterface.Commands.DialogStart.event		= "BI_DialogStart";
	objLandInterface.Commands.DialogStart.note		= LanguageConvertString(idLngFile, "land_DialogStart");

	objLandInterface.Commands.ItemsChange.enable	= true;
 	objLandInterface.Commands.ItemsChange.picNum		= 19;
	objLandInterface.Commands.ItemsChange.selPicNum		= 3;
	objLandInterface.Commands.ItemsChange.texNum		= 0;
	objLandInterface.Commands.ItemsChange.event		= "BI_ItemsChange";
	objLandInterface.Commands.ItemsChange.note		= LanguageConvertString(idLngFile, "land_ItemsChange");

	objLandInterface.Commands.TakeItem.enable		= true;
 	objLandInterface.Commands.TakeItem.picNum		= 16;
	objLandInterface.Commands.TakeItem.selPicNum		= 0;
	objLandInterface.Commands.TakeItem.texNum		= 0;
	objLandInterface.Commands.TakeItem.event		= "BI_TakeItem";
	objLandInterface.Commands.TakeItem.note			= LanguageConvertString(idLngFile, "land_TakeItem");

	objLandInterface.Commands.PlaceItem.enable		= true;
 	objLandInterface.Commands.PlaceItem.picNum		= 16;
	objLandInterface.Commands.PlaceItem.selPicNum		= 0;
	objLandInterface.Commands.PlaceItem.texNum		= 0;
	objLandInterface.Commands.PlaceItem.event		= "BI_PlaceItem";
	objLandInterface.Commands.PlaceItem.note		= LanguageConvertString(idLngFile, "land_PlaceItem");

	objLandInterface.Commands.UseBox.enable			= true;
 	objLandInterface.Commands.UseBox.picNum		    = 16;
	objLandInterface.Commands.UseBox.selPicNum		= 0;
	objLandInterface.Commands.UseBox.texNum		= 0;
	objLandInterface.Commands.UseBox.event			= "BI_UseBox";
	objLandInterface.Commands.UseBox.note			= LanguageConvertString(idLngFile, "land_UseBox");

	objLandInterface.Commands.DeadBox.enable			= true;
 	objLandInterface.Commands.DeadBox.picNum		    = 20;
	objLandInterface.Commands.DeadBox.selPicNum		= 4;
	objLandInterface.Commands.DeadBox.texNum		= 0;
	objLandInterface.Commands.DeadBox.event			= "BI_DeadBox";
	objLandInterface.Commands.DeadBox.note			= GetConvertStrWithReplace("Variable_LandInterface_1", "Battle_Interface.txt", "#space#", " ");
	// диалог сам с собой -->
	objLandInterface.Commands.TalkSelf.enable	= true;
 	objLandInterface.Commands.TalkSelf.picNum	 	= 18;
	objLandInterface.Commands.TalkSelf.selPicNum	= 2;
	objLandInterface.Commands.TalkSelf.texNum		= 0;
	objLandInterface.Commands.TalkSelf.event		= "BI_TalkSelf";
	objLandInterface.Commands.TalkSelf.note		    = GetConvertStrWithReplace("Variable_LandInterface_2", "Battle_Interface.txt", "#space#", " ");
	// диалог сам с собой <--

	// "Покурить" - по образцу ItemsUse/UseFood; блок создан ПЕРЕД Craft, чтобы кнопка шла прямо перед "Крафтинг" (порядок = порядок создания атрибутов Commands)
	objLandInterface.Commands.Smoke.enable			= true;
	objLandInterface.Commands.Smoke.picNum			= 20;
	objLandInterface.Commands.Smoke.selPicNum		= 4;
	objLandInterface.Commands.Smoke.texNum			= 0;
	objLandInterface.Commands.Smoke.event			= "BI_Smoke";
	objLandInterface.Commands.Smoke.note			= LanguageConvertString(idLngFile, "land_Smoke");

	objLandInterface.Commands.Craft.enable	= true;
 	objLandInterface.Commands.Craft.picNum	 	= 48;
	objLandInterface.Commands.Craft.selPicNum	= 32;
	objLandInterface.Commands.Craft.texNum		= 0;
	objLandInterface.Commands.Craft.event		= "BI_Craft";
	objLandInterface.Commands.Craft.note		= GetConvertStrWithReplace("Variable_LandInterface_3", "Battle_Interface.txt", "#space#", " ");

	objLandInterface.Commands.ActivateRush.enable	= true;
	objLandInterface.Commands.ActivateRush.picNum	= 28;
	objLandInterface.Commands.ActivateRush.selPicNum		= 12;
	objLandInterface.Commands.ActivateRush.texNum		= 0;
	objLandInterface.Commands.ActivateRush.event	= "BI_ActivateRush";
	objLandInterface.Commands.ActivateRush.note		= LanguageConvertString(idLngFile, "land_ActivateRush");

	objLandInterface.Commands.Exit_Deck.enable		= true;
	objLandInterface.Commands.Exit_Deck.picNum		= 30;
	objLandInterface.Commands.Exit_Deck.selPicNum		= 14;
	objLandInterface.Commands.Exit_Deck.texNum		= 0;
	objLandInterface.Commands.Exit_Deck.event		= "BI_Exit_Deck";
	objLandInterface.Commands.Exit_Deck.note		= LanguageConvertString(idLngFile, "land_Exit");
	// boal <--
	// список пользовательских картинок
	LanguageCloseFile(idLngFile);
	// go to icons
	int idxloc = FindLoadedLocation();
	string outGroupName = "";
	RecalculateHireCrew(idxloc);  // to_do убрать на таймер
	if(idxloc>=0 && CheckAttribute(&Locations[idxloc],"fastreload"))
	{
		outGroupName = Locations[idxloc].fastreload;
		CreateReloadPaths(outGroupName);
	}

	objLandInterface.ManSign.useUDFBars = true;
	objLandInterface.ManSign.UDFColor1 = ARGB(255,128,128,128);
	objLandInterface.ManSign.UDFColor2 = ARGB(255,0,255,0);

	if (sti(InterfaceStates.InterfaceSelection) != KRUGLYI)
	{
		objLandInterface.ManSign.UDFWidth 				= makeint(59.0 * fHtRatio);
		objLandInterface.ManSign.UDFHeight 				= makeint(3.0 * fHtRatio);
		objLandInterface.ManSign.UDFPos2 				= makeint(20.0 * fHtRatio)+","+makeint(85.0 * fHtRatio);
		objLandInterface.ManSign.UDFPos1 				= makeint(20.0 * fHtRatio)+","+makeint(85.0 * fHtRatio);
		objLandInterface.ManSign.UDFOffsets 			= "0,"+makeint(85.0 * fHtRatio);

		objLandInterface.ManSign.backtexturename		= "battle_interface\Char_Border.dds";
		objLandInterface.ManSign.backcolor				= argb(255,128,128,128);
		objLandInterface.ManSign.backuv					= "0.0,0.0,1.0,1.0";
		fTmp 											= makeint(-10.0 * fHtRatio);
		fTmp2 											= makeint(-5.0 * fHtRatio);
		objLandInterface.ManSign.backoffset				= fTmp + "," + fTmp2;
		objLandInterface.ManSign.backiconsize			= makeint(64.0 * fHtRatio)+","+makeint(74.0 * fHtRatio);

		objLandInterface.ManSign.alarmtexturename		= "battle_interface\AlarmQ.dds";
		objLandInterface.ManSign.alarmhighcolor			= argb(255,168,28,28);
		objLandInterface.ManSign.alarmlowcolor			= argb(64,168,28,28);
		objLandInterface.ManSign.alarmuptime			= 0.5;
		objLandInterface.ManSign.alarmdowntime			= 1.5;
		objLandInterface.ManSign.alarmuv				= "0.0,0.0,1.0,1.0";
		fTmp 											= makeint(-10.0 * fHtRatio);
		fTmp2 											= makeint(-10.0 * fHtRatio);
		objLandInterface.ManSign.alarmoffset			= fTmp + "," + fTmp2;
		fTmp 											= makeint(62.0 * fHtRatio);
		objLandInterface.ManSign.alarmiconsize			= fTmp + "," + fTmp;

		objLandInterface.ManSign.manstatetexturename	= "battle_interface\ShipHP_SP.dds";
		objLandInterface.ManSign.manstatecolor			= argb(255,128,128,128);
		// LEO: новая ShipHP_SP.dds (12x84) = две вертикальные полоски по 6px: красная(HP) слева [UV 0..0.5], синяя(энергия) справа [0.5..1.0], полная высота.
		objLandInterface.ManSign.manhpuv				= "0.0,0.0,0.5,1.0";   // красная полоска, вся высота
		objLandInterface.ManSign.manenegryuv			= "0.5,0.0,1.0,1.0";   // синяя полоска, вся высота

		// LEO: тонкие вертикальные бары по краям рамки портрета (HP — левый край, энергия — правый). ПОДГОНЯЕМЫЕ числа ниже.
		fTmp 											= makeint(-44.5 * fHtRatio);  // X-центр HP: левый край портрета
		fTmp2 											= makeint(-11.0 * fHtRatio);  // Y-центр: ВРОВЕНЬ с портретом (на 1px выше центра лица)
		objLandInterface.ManSign.manhpoffset			= fTmp + "," + fTmp2;
		fTmp 											= makeint(6.0 * fHtRatio);    // ШИРИНА полоски (тонкая)
		fTmp2 											= makeint(63.0 * fHtRatio);   // ВЫСОТА = высота портрета (лица)
		objLandInterface.ManSign.manhpiconsize			= fTmp + "," + fTmp2;

		fTmp 											= makeint(24.5 * fHtRatio);   // X-центр энергии: правый край портрета
		fTmp2 											= makeint(-11.0 * fHtRatio);  // Y-центр: ВРОВЕНЬ с портретом (на 1px выше центра лица)
		objLandInterface.ManSign.manenegryoffset		= fTmp + "," + fTmp2;
		fTmp 											= makeint(6.0 * fHtRatio);
		fTmp2 											= makeint(63.0 * fHtRatio);   // ВЫСОТА = высота портрета (лица)
		objLandInterface.ManSign.manenergyiconsize		= fTmp + "," + fTmp2;

		objLandInterface.ManSign.manstatetemptexturename	= "battle_interface\ShipHP_SP.dds";
		objLandInterface.ManSign.manhptempcolor 			= argb(255, 255, 100, 100);
		objLandInterface.ManSign.manenergytempcolor 		= argb(255, 100, 100, 255);
		objLandInterface.ManSign.manhptempuv 				= objLandInterface.ManSign.manhpuv;
		objLandInterface.ManSign.manenegrytempuv 			= objLandInterface.ManSign.manenegryuv;
		objLandInterface.ManSign.manhptempoffset 			= objLandInterface.ManSign.manhpoffset;
		objLandInterface.ManSign.manhptempiconsize 			= objLandInterface.ManSign.manhpiconsize;
		objLandInterface.ManSign.manenegrytempoffset 		= objLandInterface.ManSign.manenegryoffset;
		objLandInterface.ManSign.manenergytempiconsize 		= objLandInterface.ManSign.manenergyiconsize;

		objLandInterface.ManSign.gunchargetexturename	= "battle_interface\GunCharge_CSP.dds"; // LEO: Тут у нас другой GUI
		objLandInterface.ManSign.gunchargecolor			= argb(255,0, 250, 154);
		objLandInterface.ManSign.gunchargebackcolor		= argb(255,0, 0, 0);
		objLandInterface.ManSign.gunchargeuv			= "0.0,0.0,1.0,1.0";
		objLandInterface.ManSign.gunchargeprogress		= "0.0625, 0.219, 0.359, 0.5, 0.641, 0.781, 0.983";

		fTmp 											= makeint(-10.0 * fHtRatio);
		fTmp2 											= makeint(-48.0 * fHtRatio);
		objLandInterface.ManSign.gunchargeoffset		= fTmp + "," + fTmp2;
		fTmp 											= makeint(80.0 * fHtRatio);
		fTmp2 											= makeint(20.0 * fHtRatio);
		objLandInterface.ManSign.gunchargeiconsize		= fTmp + "," + fTmp2;

		objLandInterface.ManSign.manfacecolor			= argb(255,128,128,128);
		fTmp 											= makeint(-10.0 * fHtRatio);
		fTmp2 											= makeint(-10.0 * fHtRatio);
		objLandInterface.ManSign.manfaceoffset			= fTmp + "," + fTmp2;
		fTmp 											= makeint(62.0 * fHtRatio);
		objLandInterface.ManSign.manfaceiconsize		= fTmp + "," + fTmp;

		// LEO: Сигналы абордажников. Мастер BoardingSignals (главный чекбокс опции) гейтит обе под-опции;
		// под-опции PortraitShakeEnable/PortraitPingEnable — из под-окна. Числовые параметры тюнятся ЗДЕСЬ.
		int khBoardSig = 1;
		if(CheckAttribute(&InterfaceStates,"BoardingSignals")) khBoardSig = sti(InterfaceStates.BoardingSignals);

		// тряска блока (портрет+рамка+бары) при получении урона
		objLandInterface.ManSign.shakeenable			= 1;				// 0 = выкл
		if(CheckAttribute(&InterfaceStates,"PortraitShakeEnable")) objLandInterface.ManSign.shakeenable = sti(InterfaceStates.PortraitShakeEnable);
		if(khBoardSig == 0) objLandInterface.ManSign.shakeenable = 0;		// мастер выкл -> тряска выкл
		objLandInterface.ManSign.shakeamp				= 3.0 * fHtRatio;	// амплитуда, пиксели (масштаб по разрешению)
		objLandInterface.ManSign.shaketime				= 0.28;				// длительность затухания, сек

		// пинг (мигание портрета при HP < порога), один блинк+шейк при входе в зону, затем мигание
		objLandInterface.ManSign.pingenable				= 1;				// 0 = выкл
		if(CheckAttribute(&InterfaceStates,"PortraitPingEnable")) objLandInterface.ManSign.pingenable = sti(InterfaceStates.PortraitPingEnable);
		if(khBoardSig == 0) objLandInterface.ManSign.pingenable = 0;		// мастер выкл -> пинг выкл
		objLandInterface.ManSign.pingthreshold			= 0.3;				// порог HP (доля 0..1), ниже которого мигает (= 30%)
		objLandInterface.ManSign.pingblinkfreq			= 5.0;				// частота мигания, Гц
		objLandInterface.ManSign.pingblinkmin			= 0.5;				// мин. множитель яркости при мигании (0..1)
		objLandInterface.ManSign.pingflashtime			= 0.5;				// длительность РАЗОВОЙ вспышки (блинк) при входе в зону, сек
		objLandInterface.ManSign.pingflashamp			= 2.0;				// сила вспышки сверх нормы (1 = до x2 яркости на пике)

		// LEO: догоняющая («призрачная») шкала урона на полосках HP/энергии портрета — все параметры в скрипт
		objLandInterface.ManSign.manstateghoston		= 1;				// 0 = выкл
		objLandInterface.ManSign.manstateghostspeed		= 7.0;				// скорость стекания хвоста (больше = быстрее)
		objLandInterface.ManSign.manstateghosthold		= 0.12;				// задержка хвоста перед стеканием, сек
		objLandInterface.ManSign.manstateghostcolor		= argb(255,255,255,255); // цвет/прозрачность хвоста (белый)

		objLandInterface.ManSign.commandlistverticaloffset = -36 * fHtRatio;
		fTmp 											= makeint(60.0 * fHtRatio);
		fTmp2 											= makeint(85.0 * fHtRatio);

		objLandInterface.ManSign.gunreloadtexturename	= "";
		objLandInterface.ManSign.gunreloadcolor 		= ARGB(255, 0, 255, 62);
		objLandInterface.ManSign.gunreloadbackcolor		= ARGB(255, 0, 255, 62);
		objLandInterface.ManSign.gunreloadUV			= "0.0,0.0,1.0,1.0";
		fTmp 											= makeint(-10.0 * fHtRatio);
		fTmp2 											= makeint(26.0 * fHtRatio);
		objLandInterface.ManSign.gunreloadoffset		= fTmp + "," + fTmp2;
		fTmp 											= makeint(56.0 * fHtRatio);
		fTmp2 											= makeint(5.0 * fHtRatio);
		objLandInterface.ManSign.gunreloadiconsize		= fTmp + "," + fTmp2;
	}
	else
	{

		///////////////////////////////////////////////////////////////////
		/// НОВЫЙ HUD НА ЗАМЕНУ СТАНДАРТНОГО BY JOHNNY88
		///////////////////////////////////////////////////////////////////
		objLandInterface.ManSign.UDFWidth 				= makeint(38.0 * fHtRatio);
		objLandInterface.ManSign.UDFHeight 				= makeint(10.0 * fHtRatio);
		objLandInterface.ManSign.UDFPos2 				= makeint(41.0 * fHtRatio)+","+makeint(81.0 * fHtRatio);
		objLandInterface.ManSign.UDFPos1 				= makeint(41.0 * fHtRatio)+","+makeint(81.0 * fHtRatio);
		objLandInterface.ManSign.UDFOffsets 			= "0,"+makeint(85.0 * fHtRatio);

		// подложка иконки ГГ и офицеров
		objLandInterface.ManSign.backtexturename		= "battle_interface\CharBackIcon.dds";
		objLandInterface.ManSign.backcolor				= argb(255,128,128,128);
		objLandInterface.ManSign.backuv					= "0.0,0.0,1.0,1.0";
		fTmp 											= makeint(0.0 * fHtRatio);
		fTmp2 											= makeint(-12.0 * fHtRatio);
		objLandInterface.ManSign.backoffset				= fTmp + "," + fTmp2;
		fTmp 											= makeint(90.0 * fHtRatio);
		objLandInterface.ManSign.backiconsize			= fTmp + "," + fTmp;

		// тревога на портрете персонажа
		objLandInterface.ManSign.alarmtexturename		= "battle_interface\AlarmBack.dds";
		objLandInterface.ManSign.alarmhighcolor			= argb(255,168,28,28);
		objLandInterface.ManSign.alarmlowcolor			= argb(64,168,28,28);
		objLandInterface.ManSign.alarmuptime			= 0.5;
		objLandInterface.ManSign.alarmdowntime			= 1.5;
		objLandInterface.ManSign.alarmuv				= "0.0,0.0,1.0,1.0";
		fTmp 											= makeint(0.0 * fHtRatio);
		fTmp2 											= makeint(-16.0 * fHtRatio);
		objLandInterface.ManSign.alarmoffset			= fTmp + "," + fTmp2;
		fTmp 											= makeint(92.0 * fHtRatio);
		objLandInterface.ManSign.alarmiconsize			= fTmp + "," + fTmp;

		objLandInterface.ManSign.manstatetexturename	= "battle_interface\Char_State.dds";
		objLandInterface.ManSign.manstatecolor			= argb(255,128,128,128);
		objLandInterface.ManSign.manhpuv				= "0.0,0.13,0.72,0.89";
		objLandInterface.ManSign.manenegryuv			= "0.30,0.13,1.0,0.89";

		// индикаторы ХП и энергии
		fTmp 											= makeint(-14.0 * fHtRatio);		// положение индикатора ХП по горизнтали
		fTmp2 											= makeint(-11.0 * fHtRatio);		// положение индикатора ХП по вертикали
		objLandInterface.ManSign.manhpoffset			= fTmp + "," + fTmp2;
		fTmp 											= makeint(61.0 * fHtRatio);			// размереры индикатора ХП
		fTmp2 											= makeint(68.5 * fHtRatio);
		objLandInterface.ManSign.manhpiconsize			= fTmp + "," + fTmp2;
		fTmp 											= makeint(14.0 * fHtRatio);			// положение индикатора энергии по горизнтали
		fTmp2 											= makeint(-11.0 * fHtRatio);		// положение индикатора энергии по вертикали
		objLandInterface.ManSign.manenegryoffset		= fTmp + "," + fTmp2;
		fTmp 											= makeint(61.0 * fHtRatio);			// размереры индикатора энергии
		fTmp2 											= makeint(68.5 * fHtRatio);
		objLandInterface.ManSign.manenergyiconsize		= fTmp + "," + fTmp2;

		// индикаторы ХП и энергии
		objLandInterface.ManSign.manstatetemptexturename	= "battle_interface\Char_State.dds";
		objLandInterface.ManSign.manhptempcolor 			= argb(255, 255, 100, 100);
		objLandInterface.ManSign.manenergytempcolor 		= argb(255, 100, 100, 255);
		objLandInterface.ManSign.manhptempuv = objLandInterface.ManSign.manhpuv;
		objLandInterface.ManSign.manenegrytempuv = objLandInterface.ManSign.manenegryuv;
		objLandInterface.ManSign.manhptempoffset = objLandInterface.ManSign.manhpoffset;
		objLandInterface.ManSign.manhptempiconsize = objLandInterface.ManSign.manhpiconsize;
		objLandInterface.ManSign.manenegrytempoffset = objLandInterface.ManSign.manenegryoffset;
		objLandInterface.ManSign.manenergytempiconsize = objLandInterface.ManSign.manenergyiconsize;

		// LEO: догоняющая шкала урона (ghost) для КРУГЛОГО интерфейса — хвост рисуется ТЕКСТУРОЙ Char_State
		//      (форма по дуге через battle_texAlphaColorRectangle). Параметры как в квадрате.
		objLandInterface.ManSign.manstateghoston	= 1;
		objLandInterface.ManSign.manstateghostspeed	= 7.0;
		objLandInterface.ManSign.manstateghosthold	= 0.12;
		objLandInterface.ManSign.manstateghostcolor	= argb(255,255,255,255);

		// индикатор пуль
		objLandInterface.ManSign.gunchargetexturename	= "battle_interface\GunCharge.dds";
		objLandInterface.ManSign.gunchargecolor			= argb(255,0, 250, 154);
		objLandInterface.ManSign.gunchargebackcolor		= argb(255,0, 0, 0);
		objLandInterface.ManSign.gunchargeuv			= "0.0,0.0,1.0,1.0";
		objLandInterface.ManSign.gunchargeprogress		= "0.0625, 0.219, 0.359, 0.5, 0.641, 0.781, 0.983";
		fTmp 											= makeint(0.0 * fHtRatio); // Позиция по горизонтали
		fTmp2 											= makeint(-50.0 * fHtRatio); // Позиция по вертикали
		objLandInterface.ManSign.gunchargeoffset		= fTmp + "," + fTmp2;
		fTmp 											= makeint(66.0 * fHtRatio); // Ширина по горизонтали
		fTmp2 											= makeint(15.0 * fHtRatio); // Высота по вертикали
		objLandInterface.ManSign.gunchargeiconsize		= fTmp + "," + fTmp2;
		
		// портерт
		objLandInterface.ManSign.manfacecolor			= argb(255,128,128,128);
		fTmp 											= makeint(0.0 * fHtRatio); // Позиция по горизонтали
		fTmp2											= makeint(-16.0 * fHtRatio); // Позиция по вертикали
		objLandInterface.ManSign.manfaceoffset			= fTmp + "," + fTmp2;
		fTmp 											= makeint(58.0 * fHtRatio); // Размер иконки
		objLandInterface.ManSign.manfaceiconsize		= fTmp + "," + fTmp;
		
		objLandInterface.ManSign.commandlistverticaloffset = -36 * fHtRatio;
		fTmp 											= makeint(60.0 * fHtRatio);
		fTmp2 											= makeint(85.0 * fHtRatio);

		// индикатор дозарядки пистоля
		objLandInterface.ManSign.gunreloadtexturename	= "";
		objLandInterface.ManSign.gunreloadcolor 		= ARGB(255, 0, 255, 62);
		objLandInterface.ManSign.gunreloadbackcolor		= ARGB(255, 0, 255, 62);
		objLandInterface.ManSign.gunreloadUV			= "0.0,0.0,1.0,1.0";
		fTmp 											= makeint(0.0 * fHtRatio); // Позиция по горизонтали
		fTmp2 											= makeint(20.0 * fHtRatio); // Позиция по вертикали
		objLandInterface.ManSign.gunreloadoffset		= fTmp + "," + fTmp2;
		fTmp 											= makeint(39.0 * fHtRatio); // Ширина по горизонтали
		fTmp2 											= makeint(10.0 * fHtRatio); // Высота по вертикали
		objLandInterface.ManSign.gunreloadiconsize		= fTmp + "," + fTmp2;
	}

	fTmp    = makeint(60.0 * fHtRatio);
	fTmp2   = makeint(85.0 * fHtRatio);

	for(i = 1; i<=MAX_NUM_FIGHTERS + 1; i++) {
		string sOffsetIcon = "iconoffset" + i;
		objLandInterface.ManSign.(sOffsetIcon) = fTmp + "," + (fTmp + (i-1)*fTmp2);
	}

	int nLoc = FindLoadedLocation();
	if(nLoc >= 0)
	{
		int nFile = LanguageOpenFile("LocLables.txt");
		if(nFile >= 0) {
			objLandInterface.textinfo.islandname.font = "interface_button";
			objLandInterface.textinfo.islandname.scale = 1.2 * fHtRatio;
			objLandInterface.textinfo.islandname.pos.x = sti(showWindow.right) - RecalculateHIcon(makeint(130 * fHtRatio));
			objLandInterface.textinfo.islandname.pos.y = RecalculateVIcon(makeint(10 * fHtRatio));
			if (CheckAttribute(&locations[nLoc],"islandId"))
			{
				if (locations[nLoc].islandId != "Mein")
				{
					objLandInterface.textinfo.islandname.text = XI_convertString("Island:") + LanguageConvertString(nFile, locations[nLoc].islandId);
				}
				else
				{
					objLandInterface.textinfo.islandname.text = LanguageConvertString(nFile, locations[nLoc].islandId);
				}
			}
			else
			{
				objLandInterface.textinfo.islandname.text = "";
			}
			objLandInterface.textinfo.villagename.font = "interface_button";
			objLandInterface.textinfo.villagename.scale = 1.2 * fHtRatio;
			objLandInterface.textinfo.villagename.pos.x = sti(showWindow.right) - RecalculateHIcon(makeint(130 * fHtRatio));
			objLandInterface.textinfo.villagename.pos.y = RecalculateVIcon(makeint(40 * fHtRatio));

			objLandInterface.textinfo.locationname.font = "interface_button";
			objLandInterface.textinfo.locationname.scale = 1.2 * fHtRatio;
			objLandInterface.textinfo.locationname.pos.x = sti(showWindow.right) - RecalculateHIcon(makeint(130 * fHtRatio));
			objLandInterface.textinfo.locationname.pos.y = RecalculateVIcon(makeint(70 * fHtRatio));

            string sCaimanName = PChar.ColonyBuilding.ColonyName;

			if (!CheckAttribute(&locations[nLoc],"fastreload"))
			{
				objLandInterface.textinfo.villagename.text = "";

				if(CheckAttribute(&Locations[nLoc], "islandId"))
				{
					if(Locations[nLoc].islandId == "Caiman")
					{
						if(sCaimanName == "")
						{
							sCaimanName = GetConvertStrWithReplace("Variable_LandInterface_4", "Battle_Interface.txt", "#space#", " ");
						}

						if(PChar.ColonyBuilding.Stage != "0")
						{
							objLandInterface.textinfo.villagename.text = XI_ConvertString("Colony:") + sCaimanName;
						}
					}
				}
			}
			else
			{
				objLandInterface.textinfo.villagename.text = XI_ConvertString("Colony:") + LanguageConvertString(nFile, locations[nLoc].fastreload + " Town");

				bool bCaiman = false;
				if(CheckAttribute(&Locations[nLoc], "islandId"))
				{
					if(Locations[nLoc].islandId == "Caiman") bCaiman = true;
				}

				if(locations[nLoc].fastreload == "Caiman" || locations[nLoc].fastreload == "CaimanSmall" || bCaiman)
				{
					if(sCaimanName == "")
					{
						sCaimanName = GetConvertStrWithReplace("Variable_LandInterface_5", "Battle_Interface.txt", "#space#", " ");
					}

					objLandInterface.textinfo.villagename.text = XI_ConvertString("Colony:") + sCaimanName;
				}
			}
			objLandInterface.textinfo.locationname.text = LanguageConvertString(nFile, locations[nLoc].id.label);
			if (CheckAttribute(pchar,"boatinfo"))
			{
				ref boatinfo = &Characters[sti(pchar.boatinfo)];
				objLandInterface.textinfo.locationname.text = XI_ConvertString(RealShips[sti(boatinfo.Ship.Type)].BaseName) + " ''" + boatinfo.Ship.Name + "''";
				DeleteAttribute(pchar,"boatinfo");
			}
			LanguageCloseFile( nFile );
		}
	}
	objLandInterface.textinfo.datatext.font = "interface_button";
	objLandInterface.textinfo.datatext.scale = 1.2 * fHtRatio;
	objLandInterface.textinfo.datatext.pos.x = sti(showWindow.right) - RecalculateHIcon(makeint(150 * fHtRatio));
	objLandInterface.textinfo.datatext.pos.y = RecalculateVIcon(makeint(100 * fHtRatio));
	RefreshLandTime();
	objLandInterface.textinfo.datatext.refreshable = true;
	
	//получение очков навыков
	string EXP;
	for (int z = 1; z<9;z++)
	{
		EXP = "EXP"+z;
		objLandInterface.textinfo.(EXP).font = "interface_normal";
		objLandInterface.textinfo.(EXP).scale = 1.2 * fHtRatio;
		objLandInterface.textinfo.(EXP).align = "right"; // LEO: выравнивание по правому краю (движок bi_utils умеет align на суше)
		objLandInterface.textinfo.(EXP).pos.x = sti(showWindow.right) - RecalculateHIcon(makeint(43 * fHtRatio)); // правый край (align=right -> pos.x = правая граница)
		objLandInterface.textinfo.(EXP).pos.y = RecalculateVIcon(makeint((110+(20*z)) * fHtRatio));
		objLandInterface.textinfo.(EXP).refreshable = true;
		objLandInterface.textinfo.(EXP).text = "";
	}

	if(CheckAttribute(loadedLocation,"fastreload")) // подсказка только там, где она нужна
	{
		objLandInterface.textinfo.AltInfo.font = "interface_normal";
		objLandInterface.textinfo.AltInfo.color = argb(243,254,252,169);
		objLandInterface.textinfo.AltInfo.scale = 1.1 * fHtRatio;
		objLandInterface.textinfo.AltInfo.pos.x = sti(showWindow.left) + RecalculateHIcon(300 * fHtRatio);
		objLandInterface.textinfo.AltInfo.pos.y = RecalculateVIcon(20 * fHtRatio);
		objLandInterface.textinfo.AltInfo.refreshable = true;

		objLandInterface.textinfo.AltInfo1.font = "interface_normal";
		objLandInterface.textinfo.AltInfo1.scale = 1.1 * fHtRatio;
		objLandInterface.textinfo.AltInfo1.pos.x = sti(showWindow.left) + RecalculateHIcon(285 * fHtRatio);
		objLandInterface.textinfo.AltInfo1.pos.y = RecalculateVIcon(40 * fHtRatio);
		objLandInterface.textinfo.AltInfo1.refreshable = true;

		objLandInterface.textinfo.AltInfo2.font = "interface_normal";
		objLandInterface.textinfo.AltInfo2.scale = 1.1 * fHtRatio;
		objLandInterface.textinfo.AltInfo2.pos.x = sti(showWindow.left) + RecalculateHIcon(285 * fHtRatio);
		objLandInterface.textinfo.AltInfo2.pos.y = RecalculateVIcon(60 * fHtRatio);
		objLandInterface.textinfo.AltInfo2.refreshable = true;

		objLandInterface.textinfo.AltInfo3.font = "interface_normal";
		objLandInterface.textinfo.AltInfo3.scale = 1.1 * fHtRatio;
		objLandInterface.textinfo.AltInfo3.pos.x = sti(showWindow.left) + RecalculateHIcon(306 * fHtRatio);
		objLandInterface.textinfo.AltInfo3.pos.y = RecalculateVIcon(80 * fHtRatio);
		objLandInterface.textinfo.AltInfo3.refreshable = true;
	}

	objLandInterface.CommandList.CommandMaxIconQuantity = 15;
	objLandInterface.CommandList.CommandIconSpace = 1;
	objLandInterface.CommandList.CommandIconLeft = makeint(110 * fHtRatio);//157;
	objLandInterface.CommandList.CommandIconWidth = RecalculateHIcon(makeint(54 * fHtRatio));
	objLandInterface.CommandList.CommandIconHeight = RecalculateVIcon(makeint(54 * fHtRatio));

	objLandInterface.CommandList.CommandNoteFont = "interface_button";
	objLandInterface.CommandList.CommandNoteColor = argb(255,255,255,255);
	objLandInterface.CommandList.CommandNoteScale = 1.2 * fHtRatio;
	objLandInterface.CommandList.CommandNoteOffset = RecalculateHIcon(0) + "," + RecalculateVIcon(makeint(-50 * fHtRatio));

	objLandInterface.CommandList.UDArrow_Texture = "battle_interface\arrowly.dds";
	objLandInterface.CommandList.UDArrow_UV_Up = "0.0,1.0,1.0,0.0";
	objLandInterface.CommandList.UDArrow_UV_Down = "0.0,0.0,1.0,1.0";
	objLandInterface.CommandList.UDArrow_Size = RecalculateHIcon(makeint(32 * fHtRatio)) + "," + RecalculateVIcon(makeint(32 * fHtRatio));
	objLandInterface.CommandList.UDArrow_Offset_Up = RecalculateHIcon(makeint(-41 * fHtRatio)) + "," + RecalculateVIcon(makeint(-30 * fHtRatio));
	objLandInterface.CommandList.UDArrow_Offset_Down = RecalculateHIcon(makeint(-41 * fHtRatio)) + "," + RecalculateVIcon(makeint(46 * fHtRatio));

	ModifyTextInfo();

	SendMessage(&objLandInterface,"l",MSG_BATTLE_LAND_START);
}

void ModifyTextInfo()
{
	// LEO: сюда попадают и вне локации - Alt в главном меню, смена интерфейса в настройках.
	//   ⚠️ Проверять через IsEntity(&loadedLocation) НЕЛЬЗЯ: до первой загрузки локации ссылка
	//   не инициализирована, и взятие адреса роняет игру прямо в IsEntity. Спрашиваем у движка.
	if(FindLoadedLocation() < 0) return;
	if(bAltInfo)
	{
		objLandInterface.textinfo.AltInfo4.text = "";
		if(CheckAttribute(loadedLocation,"fastreload"))
		{
			objLandInterface.textinfo.AltInfo.text  = GetConvertStrWithReplace("Variable_LandInterface_6", "Battle_Interface.txt", "#space#", " ");
			objLandInterface.textinfo.AltInfo1.text = GetConvertStrWithReplace("Variable_LandInterface_7", "Battle_Interface.txt", "#space#", " ");
			objLandInterface.textinfo.AltInfo2.text = GetConvertStrWithReplace("Variable_LandInterface_8", "Battle_Interface.txt", "#space#", " ");
			objLandInterface.textinfo.AltInfo3.text = GetConvertStrWithReplace("Variable_LandInterface_9", "Battle_Interface.txt", "#space#", " ");

		}
		else
		{
			objLandInterface.textinfo.AltInfo.text  = " ";
			objLandInterface.textinfo.AltInfo1.text = " ";
			objLandInterface.textinfo.AltInfo2.text = " ";
			objLandInterface.textinfo.AltInfo3.text = " ";
		}
	}
	else
	{
		objLandInterface.textinfo.AltInfo.text  =  " ";
		objLandInterface.textinfo.AltInfo1.text =  " ";
		objLandInterface.textinfo.AltInfo2.text =  " ";
		objLandInterface.textinfo.AltInfo3.text = " ";
	}
}

void RefreshChargeTime()
{
	i = Dead_FindCloseBody();
	if (i != -1)
	{
		Log_SetActiveAction("DeadBox");
		dead = true;
	}
	else
	{
		if (dead)
		{
			Log_SetActiveAction("Nothing");
			dead = false;
		}
	}
}

bool FindUserIcon(string id,ref uiref)
{
	aref arroot,ar; makearef(arroot,objLandInterface.UserIcons);
	int iMax = GetAttributesNum(arroot); //fix
	for(int i=0; i<iMax; i++)
	{
		ar = GetAttributeN(arroot,i);
		if(ar.name != id) continue;
		uiref = ar;
		return true;
	}
	return false;
}

void BLI_SetMessageParameters()
{
	objLandInterface.MessageIcons.IconWidth = RecalculateHIcon(64);
	objLandInterface.MessageIcons.IconHeight = RecalculateVIcon(24);
	objLandInterface.MessageIcons.IconDist = RecalculateVIcon(2);
	objLandInterface.MessageIcons.IconBottom = sti(showWindow.bottom)-RecalculateHIcon(80+40);
	objLandInterface.MessageIcons.IconMaxQuantity = 4;
	objLandInterface.MessageIcons.BlendTime = 3.0;
	objLandInterface.MessageIcons.FallSpeed = 22.0;
	objLandInterface.MessageIcons.argbHighBlind = argb(255,128,128,128);
	objLandInterface.MessageIcons.argbLowBlind = argb(255,68,68,68);
	objLandInterface.MessageIcons.BlindUpTime = 0.5;
	objLandInterface.MessageIcons.BlindDownTime = 1.0;
	objLandInterface.MessageIcons.texture = "battle_interface\MessageIcons.dds";
	objLandInterface.MessageIcons.TexHSize = 2;
	objLandInterface.MessageIcons.TexVSize = 2;
}

void BLI_UpdateObjectData()
{
	bGameLogSkip = 0; // LEO: страховка Журнала игры — периодически сбрасываем флаг пропуска на случай, если он где-то застрял в 1 (иначе журнал молчит)
	if(CheckAttribute(pchar, "radarPOIDirty")) // LEO: радар-POI устарел (облутан сундук) — пересчёт тут (период 400мс, правильный контекст; атрибут ставит itemsbox при выходе из сундука)
	{
		DeleteAttribute(pchar, "radarPOIDirty");
		LandRadar_BuildPOI();
	}
	// LEO: пере-тег цветов блипов свои/враги КАЖДЫЙ поллинг (~400мс) — radarcat следует за реальными отношениями групп.
	// Бой может начаться/кончиться без явного события (бойня в городе, тренировка, смена репутации/нации), поэтому
	// перетегиваем всегда (на суше; дёшево — итерация залогиненных). GetCharCat сам решает цвет по отношениям и сцене.
	LandRadar_RetagCombat();
	LandRadar_ReconcileVisibility(); // LEO: скрыть/показать миникарту по диалогу/катсцене (периодический страховщик — ловит кинокамеру/letterbox)
	bool bIsRiskAlarm = LAi_group_IsActivePlayerAlarm();
	if(sti(objLandInterface.data.Alarm)!=bIsRiskAlarm) BLI_RefreshCommandMenu();
	objLandInterface.data.Alarm = bIsRiskAlarm;

	// LEO: живой вкл/выкл HUD расходников при смене опции ConsumablesHUD (без перезагрузки локации).
	// Строим/сносим атрибуты и шлём движку рефреш imageslist+textinfo. ConsumablesBuilt хранит текущее состояние.
	int khWant = 0;
	if(CheckAttribute(&InterfaceStates,"ConsumablesHUD") && sti(InterfaceStates.ConsumablesHUD)==1) khWant = 1;
	int khRebuild = 0;
	if(sti(objLandInterface.ConsumablesBuilt) != khWant) khRebuild = 1;
	// LEO: смена заряженного боеприпаса -> пересобрать (UV динамической иконки боеприпаса меняется)
	if(khWant==1 && sti(objLandInterface.ConsAmmoPic) != Cons_AmmoPicNum(LAi_GetCharacterBulletType(pchar))) khRebuild = 1;
	// LEO: смена расходника-«пороха» (порох/капсюли/гильзы) -> пересобрать (UV иконки konsT1 меняется)
	if(khWant==1 && sti(objLandInterface.ConsPowderPic) != Cons_PowderPicNum(LAi_GetCharacterGunpowderType(pchar))) khRebuild = 1;
	// LEO: смена подопций (отключить верхний/нижний ряд) -> пересобрать
	if(khWant==1 && sti(objLandInterface.ConsumablesCfg) != (sti(InterfaceStates.ConsumablesNoTop)*2 + sti(InterfaceStates.ConsumablesNoBottom))) khRebuild = 1;
	// LEO: смена масштаба HUD (слайдер) -> пересобрать
	float khCurScale = 1.0;
	if(CheckAttribute(&InterfaceStates,"ConsumablesHUDScale")) khCurScale = stf(InterfaceStates.ConsumablesHUDScale);
	if(khCurScale < 0.5) khCurScale = 0.5;
	if(khCurScale > 2.0) khCurScale = 2.0;
	if(khWant==1 && stf(objLandInterface.ConsScaleApplied) != khCurScale) khRebuild = 1;
	// LEO: смена опции альтернативных иконок (AltIntIcons) -> пересобрать HUD на альт/обычные текстуры (UseFood/LIST_ICON2/LandCommands _Konshud).
	// Глобал AltIntIcons = текущее ПРИМЕНЁННОЕ состояние (ставится в StartBattleLandInterface); сверяем с актуальной опцией и обновляем.
	int khWantAlt = 0;
	if(sti(InterfaceStates.AltIntIcons) == 1) khWantAlt = 1; // LEO: альт-иконки независимы от интерфейса (без POTC-гейта)
	int khCurAlt = 0;
	if(AltIntIcons) khCurAlt = 1;
	if(khWant==1 && khWantAlt != khCurAlt)
	{
		AltIntIcons = (khWantAlt == 1);
		khRebuild = 1;
	}
	if(khRebuild)
	{
		if(khWant==1) BLI_BuildConsumablesHUD();
		else BLI_RemoveConsumablesHUD();
		objLandInterface.ConsumablesBuilt = khWant;
		SendMessage(&objLandInterface, "l", MSG_BATTLE_LAND_REFRESH_HUD);
	}

	aref ar,arItm;
	int i,cn;
	ref curCh;
	string attrName;
	for(i=0; i<=MAX_NUM_FIGHTERS; i++)
	{
		attrName = "id"+i;
		cn = GetOfficersIndex(pchar,i);
		if(cn==-1 || !IsEntity(&Characters[cn]))
		{
			DeleteAttribute(&objLandInterface,"data.icons."+attrName);
			continue;
		}
		curCh = GetCharacter(cn);
		makearef(ar,objLandInterface.data.icons.(attrName));
		SetCharacterIconData(cn,ar);
	}

	// LEO: HUD абордажа — две полоски суммарного здоровья команд + подписи численности.
	// Метрика = резерв (boarding_*_crew) + ГГ/живые на палубе из нужной группы. Только во время абордажа.
	if(LAi_IsBoardingProcess())
	{
		int brdI;
		int brdIx;
		ref brdC;

		// --- моя сторона: и бар, и число = ХП-пул (раненые учитываются, не только убитые) ---
		// резерв (ещё не в бою) считается полным ХП; ГГ и офицеры (они в LAI_GROUP_PLAYER) — по долям ХП.
		float brdMyHP = makefloat(boarding_player_crew);        // резерв = полное ХП
		int brdMyAlive = boarding_player_crew;                  // LEO: число над баром = живые бойцы (резерв + живые болванчики на палубе)
		if(!LAi_IsDead(GetMainCharacter())) { brdMyHP = brdMyHP + LAi_GetCharacterRelHP(GetMainCharacter()); brdMyAlive = brdMyAlive + 1; }
		for(brdI = 0; brdI < LAi_numloginedcharacters; brdI++)
		{
			brdIx = LAi_loginedcharacters[brdI];
			if(brdIx < 0) continue;
			if(brdIx == GetMainCharacterIndex()) continue;          // ГГ уже учтён
			makeref(brdC, Characters[brdIx]);
			if(!CheckAttribute(brdC, "chr_ai.group")) continue;
			if(brdC.chr_ai.group != LAI_GROUP_PLAYER) continue;
			if(LAi_IsDead(brdC)) continue;
			brdMyHP = brdMyHP + LAi_GetCharacterRelHP(brdC);         // доля ХП: раненый уменьшает остаток
			brdMyAlive = brdMyAlive + 1;                             // LEO: +1 живой болванчик
		}
		int brdMyStart = boarding_player_crew_start + 1; // ГГ не входит в *_start
		if(brdMyStart < 1) brdMyStart = 1;

		// --- сторона врага: и бар, и число = ХП-пул ---
		// LEO: индекс ГГ намеренно НЕ пропускаем — он в LAI_GROUP_PLAYER, групповой тест его и так отсечёт.
		float brdEnHP = makefloat(boarding_enemy_crew);
		int brdEnAlive = boarding_enemy_crew;                       // LEO: число под баром = живые бойцы врага (резерв + живые болванчики на палубе)
		for(brdI = 0; brdI < LAi_numloginedcharacters; brdI++)
		{
			brdIx = LAi_loginedcharacters[brdI];
			if(brdIx < 0) continue;
			makeref(brdC, Characters[brdIx]);
			if(!CheckAttribute(brdC, "chr_ai.group")) continue;
			if(brdC.chr_ai.group != LAI_GROUP_BRDENEMY) continue;
			if(LAi_IsDead(brdC)) continue;
			brdEnHP = brdEnHP + LAi_GetCharacterRelHP(brdC);
			brdEnAlive = brdEnAlive + 1;                             // LEO: +1 живой болванчик врага
		}
		int brdEnStart = boarding_enemy_crew_start;
		if(brdEnStart < 1) brdEnStart = 1;

		// --- доли 0..1 для баров (клампим: офицеры не входят в *_start, пул может дать >1) ---
		float brdMyFrac = brdMyHP / makefloat(brdMyStart);
		if(brdMyFrac > 1.0) brdMyFrac = 1.0;
		if(brdMyFrac < 0.0) brdMyFrac = 0.0;
		float brdEnFrac = brdEnHP / makefloat(brdEnStart);
		if(brdEnFrac > 1.0) brdEnFrac = 1.0;
		if(brdEnFrac < 0.0) brdEnFrac = 0.0;

		DrawCharacterHP(brdMyFrac, brdEnFrac);
		// LEO: бары = суммарное ХП (доли выше), число над/под баром = КОЛИЧЕСТВО живых бойцов (резерв + живые болванчики)
		objLandInterface.textinfo.BrdMyCrew.text    = "" + brdMyAlive;
		objLandInterface.textinfo.BrdEnemyCrew.text = "" + brdEnAlive;
	}
	else
	{
		// LEO: не абордаж — сносим полоски и гасим подписи. Процесс абордажа может завершиться
		// при ещё загруженной палубе (победа/поражение), когда EndBattleLandInterface ещё не звался,
		// иначе бары застынут с устаревшими долями. Снос идемпотентен (как в EndBattleLandInterface).
		if(bYesBoardStatus)
		{
			bYesBoardStatus = false;
			DeleteClass(&IBoardingStatus);
			DeleteAttribute(&IBoardingStatus,"");
		}
		objLandInterface.textinfo.BrdMyCrew.text    = "";
		objLandInterface.textinfo.BrdEnemyCrew.text = "";
	}

	// LEO: количества в доп. HUD расходников (опция ConsumablesHUD). Порядок совпадает с picNum в BLI_SetObjectData.
	if(CheckAttribute(&InterfaceStates,"ConsumablesHUD") && sti(InterfaceStates.ConsumablesHUD)==1)
	{
		// нижний ряд: Фрукты,Хлеб,Сыр,Рыба,Мясо,Здоровяк,Старый докер,Бодрячок — только если ряд не отключён
		if(sti(InterfaceStates.ConsumablesNoBottom) == 0)
		{
			objLandInterface.textinfo.konsBc0.text = "" + GetCharacterItem(pchar, "Food1");
			objLandInterface.textinfo.konsBc1.text = "" + GetCharacterItem(pchar, "Food2");
			objLandInterface.textinfo.konsBc2.text = "" + GetCharacterItem(pchar, "Food3");
			objLandInterface.textinfo.konsBc3.text = "" + GetCharacterItem(pchar, "Food4");
			objLandInterface.textinfo.konsBc4.text = "" + GetCharacterItem(pchar, "Food5");
			objLandInterface.textinfo.konsBc5.text = "" + GetCharacterItem(pchar, "StrengthTube");
			objLandInterface.textinfo.konsBc6.text = "" + GetCharacterItem(pchar, "EnergyTube");
			objLandInterface.textinfo.konsBc7.text = "" + GetCharacterItem(pchar, "HealthTube");
		}
		// верхний ряд: [боеприпас(динам.), порох] + 6 зелий — только если ряд не отключён
		if(sti(InterfaceStates.ConsumablesNoTop) == 0)
		{
			string khAmmoType = LAi_GetCharacterBulletType(pchar); // чем заряжено эквипнутое оружие
			if(khAmmoType == "") khAmmoType = "bullet";
			objLandInterface.textinfo.konsTc0.text = "" + GetCharacterItem(pchar, khAmmoType);   // боеприпас
			objLandInterface.textinfo.konsTc1.text = "" + GetCharacterItem(pchar, Cons_PowderItem(LAi_GetCharacterGunpowderType(pchar)));  // LEO: расходник (порох/капсюли/гильзы) по оружию
			objLandInterface.textinfo.konsTc2.text = "" + GetCharacterItem(pchar, "potion1");
			objLandInterface.textinfo.konsTc3.text = "" + GetCharacterItem(pchar, "potion2");
			objLandInterface.textinfo.konsTc4.text = "" + GetCharacterItem(pchar, "potion3");
			objLandInterface.textinfo.konsTc5.text = "" + GetCharacterItem(pchar, "potion4");
			objLandInterface.textinfo.konsTc6.text = "" + GetCharacterItem(pchar, "potionrum");
			objLandInterface.textinfo.konsTc7.text = "" + GetCharacterItem(pchar, "potionwine");
		}
	}

	PostEvent("evntBLI_Update",BLI_UPDATE_PERIOD);
}

void BLI_SetPossibleCommands()
{
	int chrMode = SendMessage(pchar,"ls",MSG_CHARACTER_EX_MSG,"IsFightMode");

	bool bTmpBool;
	bool bTmpBool2;
	bool bTmpBool3;
	bool bUseCommand = false;
	int i;
	aref rootcom,curcom;
	makearef(rootcom,objLandInterface.Commands);
	int iMax = GetAttributesNum(rootcom);
	for(i=0; i<iMax; i++)
	{
		curcom = GetAttributeN(rootcom,i);
		curcom.enable = false;
	}

	if(chrMode==0)
	{
		bTmpBool = true;
		if(LAi_group_IsActivePlayerAlarm()) bTmpBool = false;
		if(!LAi_IsCharacterControl(pchar)) bTmpBool = false;
		if(bDisableFastReload)	bTmpBool = false;
		if(!IsEnableFastTravel()) bTmpBool = false;
		// boal запрет всех переходов
		if (chrDisableReloadToLocation) bTmpBool = false;
		if (!CheckAttribute(loadedLocation,"fastreload")) bTmpBool = false;  // в каюте некуда переходить
		if (bTmpBool) // всё ещё можно переходить, провер§ем город враг
		{
		    string sNation = Colonies[FindColony(loadedLocation.fastreload)].nation;
			if (sNation != "none")
			{
				i = sti(sNation);
				bTmpBool = (GetNationRelation2MainCharacter(i) == RELATION_ENEMY) || GetRelation2BaseNation(i) == RELATION_ENEMY;
				string SNK = SKILL_SNEAK;
				int skillSNK = sti(pchar.Skill.(SNK));
				bTmpBool2 = skillSNK >= 50 && CheckNationLicence(i);
				bTmpBool3 = GetNationRelation2MainCharacter(i) != RELATION_ENEMY;
				if (bTmpBool2 && bTmpBool3) bTmpBool = false;
				if (bTmpBool && (i != PIRATE))
				{
					bTmpBool = false;
				}
				else
				{
		    		bTmpBool = true;
				}
			}
		}
		objLandInterface.Commands.FastReload.enable	= bTmpBool;
		///// boal -->
		i = -1;
		if (CheckAttribute(pchar,"dialogready")) i=sti(pchar.dialogready);
		if (i>=0)
		{
			objLandInterface.Commands.DialogStart.enable	= true;
			if (isOfficerInShip(&Characters[i], true) || CheckAttribute(&Characters[i], "IsCompanionClone"))
			{
				objLandInterface.Commands.ItemsChange.enable = true;
			}
		}
		// boal 22.01.2004 -->
		else
		// обмен с офицером всегда и везде (в абордаже нет диалога!)
		{
		    i = LAi_FindNearestVisCharacter(pchar, 1);
		    // LEO: && не ленивый — гвардим i>0 ДО GetCharacter(i) (иначе GetCharacter(-1) → спам)
		    if( i>0 ) { if( IsOfficer(GetCharacter(i)) && IsCharacterPerkOn(pchar, "SharedExperience") ) objLandInterface.Commands.ItemsChange.enable = true; }
		}
		//////// <--
		bUseCommand = true;
	}
	if (objLandInterface.Commands.DialogStart.enable == false && LAi_IsCharacterControl(pchar) && !LAi_IsFightMode(pchar) && !LAi_grp_alarmactive && !chrDisableReloadToLocation)
	{
    	objLandInterface.Commands.TalkSelf.enable = true;//boal разговор с каюте сам с собой
    	bUseCommand = true;
    }
	if (!LAi_IsFightMode(pchar) && !LAi_grp_alarmactive )
	{
    	objLandInterface.Commands.Craft.enable = true;//boal разговор с каюте сам с собой
    	bUseCommand = true;
    }
	if(GetCharacterPerkUsing(pchar,"Rush") && PChar.location != "FencingTown_Arena" && PChar.location != "FencingTown_ExitTown")
	{
		objLandInterface.Commands.ActivateRush.enable = true;
		bUseCommand = true;
	}
	if( CanBeUseItem(pchar) )
	{
		objLandInterface.Commands.ItemsUse.enable = true;
		bUseCommand = true;
	}
	if( CanBeUseFood(pchar) )
	{
		objLandInterface.Commands.UseFood.enable = true;
		bUseCommand = true;
	}
	if( CanBeUseSmoke(pchar) )
	{
		objLandInterface.Commands.Smoke.enable = true;
		bUseCommand = true;
	}
	if(CheckAttribute(pchar,"boxname"))
	{
		objLandInterface.Commands.UseBox.enable	= true;
		bUseCommand = true;
	}
	if( CheckAttribute(pchar,"activeItem") && pchar.activeItem!="" )
	{
		bUseCommand = true;
		if( CheckAttribute(pchar,"activeItem.pick") && pchar.activeItem.pick=="1" )
		{
			objLandInterface.Commands.TakeItem.enable = true;
		}
		else
		{
			objLandInterface.Commands.PlaceItem.enable = true;
		}
	}
	if( chrWaitReloadLocator != "" )
	{
		bUseCommand = true;
		objLandInterface.Commands.OutDoor.enable = true;
	}
    // boal dead can be searched 14.12.2003 -->
    i = Dead_FindCloseBody();
    if (i != -1)
    {
        objLandInterface.Commands.DeadBox.enable	= true;
		bUseCommand = true;
    }
	// boal dead can be searched 14.12.2003 <--
	// boal 20.03.2004 -->
    if (isShipInside(pchar.location) && !chrDisableReloadToLocation)
    {
       bUseCommand = true;
       objLandInterface.Commands.Exit_Deck.enable = true;
    }

	// ugeen  --> отслеживаем ситуацию взрыва или эпидемии на захваченном корабле --> покидание каюты мину§ интерфейс грабежа
	if(CheckAttribute(loadedLocation, "CabinType") && !chrDisableReloadToLocation)
	{
		if(CheckShipSituation_GenQuest())
		{
			bUseCommand = true;
			objLandInterface.Commands.Exit_Deck.enable = true;
		}
	}
	// <-- ugeen
    // boal 20.03.2004 <--
    // boal 20.03.2004 <--
    if (pchar.location == "Ship_deck")
    {
		if (CheckQuestAttribute("Munity", "Deads"))
		{
			bUseCommand = true;
			objLandInterface.Commands.Exit_Deck.enable = true;
		}
    }
	if(!bUseCommand)
	{
		SendMessage(&objLandInterface,"llllll",BI_IN_SET_COMMAND_MODE,0,-1,-1,-1,-1);
	}
}

void procFindDialogChar()
{
	int dlgChar = -1;
	if(!LAi_IsBoardingProcess())
		dlgChar = SendMessage(pchar,"ls",MSG_CHARACTER_EX_MSG,"FindDialogCharacter");

	int oldDlgChar = -1;
	if(CheckAttribute(pchar,"dialogready")) oldDlgChar = sti(pchar.dialogready);

	if(dlgChar!=oldDlgChar)
	{
		pchar.dialogready = dlgChar;
		LI_CareUpdateCommandList();
	}
	PostEvent("evntFindDialogChar",1000);
}

void BLI_ChrEnterToLocation()
{
	aref loc = GetEventData();
	aref chr = GetEventData();
	string group = GetEventData();
	string locator = GetEventData();
	aref locList,locCur;
	int i,n;

	if(sti(chr.index) != nMainCharacterIndex) return;

	if(group=="reload")
	{
		makearef(locList,loc.reload);
		n = GetAttributesNum(locList);
		for(i=0;i<n;i++)
		{
			locCur = GetAttributeN(locList,i);
			if(locCur.name == locator) break;
		}
		if(i<n)
		{
			i = FindLocation(locCur.go);
			if(i>=0)
			{
				if(CheckAttribute(&locations[i],"id.label"))
				{
					Log_SetStringToLog( LanguageConvertString(g_LocLngFileID,locations[i].id.label) );
				}
			}
		}
		LI_CareUpdateCommandList();
	}
}

void BLI_ChrExitFromLocation()
{
	LI_CareUpdateCommandList();
}

void LI_Reload()
{
	Event("Control Activation","s","ChrAction");
}

bool SetUsedPotionIcons()
{
	aref arItm, ar, uiref;
	int i, itmIdx, nq;

	bool bUsed = false;

	makearef(uiref,objLandInterface.UserIcons);
	nq = GetAttributesNum(uiref);
	for(i=0; i<nq; i++)
	{
		ar = GetAttributeN(uiref,i);
		if( CheckAttribute(ar,"potion") ) {
			DeleteAttribute(uiref,GetAttributeName(ar));
			nq--; i--;
		}
	}

	string UI_name;
	int UI_idx = 0;

	itmIdx = FindPotionFromChr(pchar, &arItm, 0);
	while(itmIdx>=0)
	{
		if(EnablePotionUsing(PChar, arItm) || EnableAntidoteUsing(PChar, arItm))
		{
			UI_idx++;
			UI_name = "potion"+UI_idx;
			objLandInterface.UserIcons.(UI_name).enable = true;
			objLandInterface.UserIcons.(UI_name).pic = GetPotionPicture(arItm);
            objLandInterface.UserIcons.(UI_name).selpic = GetPotionPicture(arItm) - 16;
			objLandInterface.UserIcons.(UI_name).tex = GetPotionTexture(arItm);
			objLandInterface.UserIcons.(UI_name).name = UI_name;
			objLandInterface.UserIcons.(UI_name).note = GetConvertStr(arItm.name, "ItemsDescribe.txt"); // подпись иконки = имя зелья
			objLandInterface.UserIcons.(UI_name).potion = arItm.id;
			bUsed = true;
		}
		itmIdx = FindPotionFromChr(pchar, &arItm, itmIdx+1);
	}
	return bUsed;
}

bool SetUsedFoodIcons()
{
	aref arItm, ar, uiref;
	int i, itmIdx, nq;

	bool bUsed = false;

	makearef(uiref,objLandInterface.UserIcons);
	nq = GetAttributesNum(uiref);
	for(i=0; i<nq; i++)
	{
		ar = GetAttributeN(uiref,i);
		if( CheckAttribute(ar,"Food") ) {
			DeleteAttribute(uiref,GetAttributeName(ar));
			nq--; i--;
		}
	}

	string UI_name;
	int UI_idx = 0;

	itmIdx = FindFoodFromChr(pchar, &arItm, 0);
	while(itmIdx>=0)
	{
		if( EnableFoodUsing(pchar,arItm) )
		{
			UI_idx++;
			UI_name = "Food"+UI_idx;
			objLandInterface.UserIcons.(UI_name).enable = true;
			objLandInterface.UserIcons.(UI_name).pic = GetFoodPicture(arItm);
            		objLandInterface.UserIcons.(UI_name).selpic = GetFoodSelectPicture(arItm);
			objLandInterface.UserIcons.(UI_name).tex = GetFoodTexture(arItm);
			objLandInterface.UserIcons.(UI_name).name = UI_name;
			objLandInterface.UserIcons.(UI_name).note = GetConvertStr(arItm.name, "ItemsDescribe.txt"); // подпись иконки = имя еды
			objLandInterface.UserIcons.(UI_name).Food = arItm.id;
			bUsed = true;
		}
		itmIdx = FindFoodFromChr(pchar, &arItm, itmIdx+1);
	}

	return bUsed;
}

bool SetUsedSmokeIcons()
{
	aref arItm, ar, uiref;
	int i, itmIdx, nq;

	bool bUsed = false;

	makearef(uiref,objLandInterface.UserIcons);
	nq = GetAttributesNum(uiref);
	for(i=0; i<nq; i++)
	{
		ar = GetAttributeN(uiref,i);
		if( CheckAttribute(ar,"Smoke") ) {
			DeleteAttribute(uiref,GetAttributeName(ar));
			nq--; i--;
		}
	}

	string UI_name;
	int UI_idx = 0;

	itmIdx = FindSmokeFromChr(pchar, &arItm, 0);
	while(itmIdx>=0)
	{
		if( EnableSmokeUsing(pchar,arItm) )
		{
			UI_idx++;
			UI_name = "Smoke"+UI_idx;
			objLandInterface.UserIcons.(UI_name).enable = true;
			objLandInterface.UserIcons.(UI_name).pic = GetSmokePicture(arItm);
			objLandInterface.UserIcons.(UI_name).selpic = GetSmokeSelectPicture(arItm);
			objLandInterface.UserIcons.(UI_name).tex = GetSmokeTexture(arItm);
			objLandInterface.UserIcons.(UI_name).name = UI_name;
			objLandInterface.UserIcons.(UI_name).note = GetConvertStr(arItm.name, "ItemsDescribe.txt"); // подпись иконки = имя трубки (Здоровяк/Старый докер/Бодрячок)
			objLandInterface.UserIcons.(UI_name).Smoke = arItm.id;
			bUsed = true;
		}
		itmIdx = FindSmokeFromChr(pchar, &arItm, itmIdx+1);
	}

	return bUsed;
}

bool SetReloadIcons()
{
	int i, nq, locidx;
	aref ar, curloc, locref, locList, uiref;

	bool bUse = false;

	makearef(uiref,objLandInterface.UserIcons);
	nq = GetAttributesNum(uiref);
	for(i=0; i<nq; i++)
	{
		ar = GetAttributeN(uiref,i);
		if( CheckAttribute(ar,"location") ) {
			DeleteAttribute(uiref,GetAttributeName(ar));
			nq--;
			i--;
		}
	}

	int idxloc = FindLoadedLocation();
	string str1,str2,fastLocName;
	string outGroupName = "";
	if(idxloc>=0 && CheckAttribute(&Locations[idxloc],"fastreload"))
	{
		outGroupName = Locations[idxloc].fastreload;

		if( CheckAttribute(&objFastReloadTable,"table."+outGroupName) )
		{
			makearef(locList,objFastReloadTable.table.(outGroupName));
			nq = GetAttributesNum(locList);
			// to port icon
					objLandInterface.UserIcons.port.enable = true;
                    objLandInterface.UserIcons.port.pic = 26;
                    objLandInterface.UserIcons.port.selpic = 10;
                    objLandInterface.UserIcons.port.tex = 1;
                    objLandInterface.UserIcons.port.name = "reloadtoport";
                    string townsack = Locations[idxloc].townsack;
                    if(townsack != "PuertoPrincipe" && townsack != "FortOrange" && townsack != "DesMoines") objLandInterface.UserIcons.port.location = townsack+"_town";
					else objLandInterface.UserIcons.port.location = townsack+"_port";
                    objLandInterface.UserIcons.port.locator = "reload1";
                    objLandInterface.UserIcons.port.note = GetNodeForIcon(1, 10);
                    bUse = true;
			for(i=0; i<nq; i++)
			{
				curloc = GetAttributeN(locList,i);
				if(!CheckFastJump(Locations[idxloc].id, curloc.location) )
				{
					continue;
				}
				fastLocName = "fr_"+(i+1);
				objLandInterface.UserIcons.(fastLocName).enable = true;
				objLandInterface.UserIcons.(fastLocName).pic = sti(curloc.pic)+16;
				objLandInterface.UserIcons.(fastLocName).selpic = curloc.pic;
				objLandInterface.UserIcons.(fastLocName).tex = 1+sti(curloc.tex);
				objLandInterface.UserIcons.(fastLocName).name = "reload"+i;
				objLandInterface.UserIcons.(fastLocName).location = curloc.location;
				objLandInterface.UserIcons.(fastLocName).note = GetNodeForIcon(1+sti(curloc.tex), sti(curloc.pic));
				if(!CheckAttribute(Locations[idxloc],"islandId")) Locations[idxloc].islandId = 0;
				if (HasSubStr(objLandInterface.UserIcons.(fastLocName).note,GetConvertStrWithReplace("Variable_LandInterface_11", "Battle_Interface.txt", "#space#", " ")))
				{
					objLandInterface.UserIcons.(fastLocName).pic = 51;
					objLandInterface.UserIcons.(fastLocName).selpic = 35;
					objLandInterface.UserIcons.(fastLocName).tex = 0;
				}
				if (Locations[idxloc].islandId == "Caiman")
				{
					if (objLandInterface.UserIcons.(fastLocName).note == GetConvertStrWithReplace("Variable_LandInterface_12", "Battle_Interface.txt", "#space#", " "))
					{
						objLandInterface.UserIcons.(fastLocName).pic = 50;
						objLandInterface.UserIcons.(fastLocName).selpic = 34;
						objLandInterface.UserIcons.(fastLocName).tex = 0;
						continue;
					}
					if (objLandInterface.UserIcons.(fastLocName).note == GetConvertStrWithReplace("Variable_LandInterface_13", "Battle_Interface.txt", "#space#", " "))
					{
						objLandInterface.UserIcons.(fastLocName).pic = 49;
						objLandInterface.UserIcons.(fastLocName).selpic = 33;
						objLandInterface.UserIcons.(fastLocName).tex = 0;
						continue;
					}
				}
				if (Locations[idxloc].islandId == "Curacao" || Locations[idxloc].islandId == "SentMartin" || Locations[idxloc].islandId == "Jamaica") // Gregg: + Ямайка (контора ГВИК в Форт-Оранже использует ту же нестандартную иконку)
				{
					if (objLandInterface.UserIcons.(fastLocName).note == GetConvertStrWithReplace("Variable_LandInterface_14", "Battle_Interface.txt", "#space#", " "))
					{
						objLandInterface.UserIcons.(fastLocName).pic = 53;
						objLandInterface.UserIcons.(fastLocName).selpic = 37;
						objLandInterface.UserIcons.(fastLocName).tex = 0;
					}
					if (objLandInterface.UserIcons.(fastLocName).note == GetConvertStrWithReplace("Variable_LandInterface_18", "Battle_Interface.txt", "#space#", " "))
					{
						objLandInterface.UserIcons.(fastLocName).pic = 54;
						objLandInterface.UserIcons.(fastLocName).selpic = 38;
						objLandInterface.UserIcons.(fastLocName).tex = 0;
					}
					continue;
				}
				if (Locations[idxloc].islandId == "Barbados")
				{
					if (objLandInterface.UserIcons.(fastLocName).note == GetConvertStrWithReplace("Variable_LandInterface_15", "Battle_Interface.txt", "#space#", " "))
					{
						objLandInterface.UserIcons.(fastLocName).pic = 50;
						objLandInterface.UserIcons.(fastLocName).selpic = 34;
						objLandInterface.UserIcons.(fastLocName).tex = 0;
						continue;
					}
				}
				if (Locations[idxloc].islandId == "Cuba")
				{
					if (objLandInterface.UserIcons.(fastLocName).note == GetConvertStrWithReplace("Variable_LandInterface_16", "Battle_Interface.txt", "#space#", " "))
					{
						objLandInterface.UserIcons.(fastLocName).pic = 52;
						objLandInterface.UserIcons.(fastLocName).selpic = 36;
						objLandInterface.UserIcons.(fastLocName).tex = 0;
						continue;
					}
				}
				if (Locations[idxloc].islandId == "LostShipsCity")
				{
					if (objLandInterface.UserIcons.(fastLocName).note == GetConvertStrWithReplace("Variable_LandInterface_17", "Battle_Interface.txt", "#space#", " "))
					{
						objLandInterface.UserIcons.(fastLocName).pic = 54;
						objLandInterface.UserIcons.(fastLocName).selpic = 38;
						objLandInterface.UserIcons.(fastLocName).tex = 0;
						continue;
					}
				}
				bUse = true;
			}
		}
	}
	int idLngFile = LanguageOpenFile("commands_name.txt");

	return bUse;
}

void SetOfficerTexture(int officerIdx)
{
	aref ar; makearef(ar,objLandInterface.Parameters);
	string attrName = "iconTexture"+officerIdx;

	int cn = GetOfficersIndex(pchar,officerIdx);
	if(cn<0) {
		DeleteAttribute(ar,attrName);
		ar.(attrName) = "";
	} else {
		ar.(attrName) = "BATTLE_INTERFACE\PORTRAITS\face_"+Characters[cn].FaceID+".tga";
	}
}

void BLI_UpdateOfficers()
{
	for(int i=0;i<=MAX_NUM_FIGHTERS;i++) {
		SetOfficerTexture(i);
	}
	for(i=0;i<=MAX_NUM_FIGHTERS;i++) {
		string sTexture;
		sTexture = "iconTexture" + i;
		SendMessage(&objLandInterface, "lls", MSG_BATTLE_LAND_SET_ICONTEX, i, objLandInterface.Parameters.(sTexture));
	}
	//End Boyer mod
	BLI_UpdateObjectData();
	LI_CareUpdateCommandList();
	SendMessage(&objLandInterface,"ls",MSG_BATTLE_LAND_MAKE_COMMAND,"cancel");  // фикс иконок офов (рефреш) boal
}

int GetPotionPicture(aref arItm)
{
	if( CheckAttribute(arItm,"potion.pic") ) {
		return sti(arItm.potion.pic);
	}
	trace("Item "+arItm.id+ " hav`t POTION.PIC attribute");
	return 0;
}

int GetPotionTexture(aref arItm)
{
	if( !CheckAttribute(arItm,"potion.tex") ) {
		trace("Item "+arItm.id+ " hav`t POTION.TEX attribute");
		return 0;
	}
	return sti(arItm.potion.tex);
}

int GetFoodPicture(aref arItm)
{
	if( CheckAttribute(arItm,"Food.pic") ) {
		return sti(arItm.Food.pic);
	}
	return 0;
}

int GetFoodSelectPicture(aref arItm)
{
	if( CheckAttribute(arItm,"Food.selpic") ) {
		return sti(arItm.Food.selpic);
	}
	return 0;
}

int GetFoodTexture(aref arItm)
{
	if( !CheckAttribute(arItm,"Food.tex") ) {
		return 0;
	}
	return sti(arItm.Food.tex);
}

int GetSmokePicture(aref arItm)
{
	if( CheckAttribute(arItm,"Smoke.pic") ) {
		return sti(arItm.Smoke.pic);
	}
	return 0;
}

int GetSmokeSelectPicture(aref arItm)
{
	if( CheckAttribute(arItm,"Smoke.selpic") ) {
		return sti(arItm.Smoke.selpic);
	}
	return 0;
}

int GetSmokeTexture(aref arItm)
{
	if( !CheckAttribute(arItm,"Smoke.tex") ) {
		return 0;
	}
	return sti(arItm.Smoke.tex);
}

// можем ли юзать хоть что то
bool CanBeUseItem(ref chref)
{
	for(int i=0; i<ITEMS_QUANTITY; i++)
	{
		if( CheckAttribute(&Items[i],"potion") && CheckAttribute(chref,"items."+Items[i].id) ) {
			if( EnablePotionUsing(chref,&Items[i]) ) {return true;}
		}
	}
	return false;
}

bool CanBeUseFood(ref chref)
{
	for(int i=0; i<ITEMS_QUANTITY; i++)
	{
		if( CheckAttribute(&Items[i],"Food") && CheckAttribute(chref,"items."+Items[i].id) ) {
			if( EnableFoodUsing(chref,&Items[i]) ) {return true;}
		}
	}
	return false;
}

bool CanBeUseSmoke(ref chref)
{
	if(sti(chref.index) != GetMainCharacterIndex()) return false; // курево только для ГГ
	for(int i=0; i<ITEMS_QUANTITY; i++)
	{
		if( CheckAttribute(&Items[i],"Smoke") && CheckAttribute(chref,"items."+Items[i].id) ) {
			if( EnableSmokeUsing(chref,&Items[i]) ) {return true;}
		}
	}
	return false;
}
object objIconsNote;
string GetNodeForIcon(int nTex, int nPic)
{
	string attrName = nTex+"x"+nPic;
	if( CheckAttribute(objIconsNote,attrName) ) return objIconsNote.(attrName);
	return "";
}

void LI_ProcessControlPress()
{
	string ControlName = GetEventData();

	switch(ControlName)
	{
		case "hk_Cure": // TO_DO не работет - у мен§ в др месте
			if( LAi_GetCharacterRelHP(pchar) < 1.0 )
			{
				string btl = FindHealthForCharacter(pchar);
				if (btl != "") DoCharacterUsedItem(pchar, btl); // LEO: без зелья в руках звать было нечего
			}
		break;

		case "LICommandsActivate":
			if (CheckAttribute(pchar, "LandTacOn")) break; // Gregg: в тактической паузе СКМ = вращение камеры, не команда-меню
			PlaySound("interface\ok.wav"); // boal даешь звуки!
			if(bAltInfo)
			{
				bAltInfo = false;
				ModifyTextInfo();
			}
		break;
	}
}

void BLI_RefreshCommandMenu()
{
	SendMessage( &objLandInterface,"l",BI_MSG_CARE_COMMANDLIST_UPDATE );
}
void LI_CareUpdateCommandList()
{
	SendMessage( &objLandInterface,"l",BI_MSG_CARE_COMMANDLIST_UPDATE );
}

void SetCharacterIconData(int chrindex, aref arData)
{
	ref chref = GetCharacter(chrindex);
	arData.chrindex = chrindex;
	arData.health = LAi_GetCharacterRelHP(chref);
	arData.energy = LAi_GetCharacterRelEnergy(chref);
	// evganat - восстановление
	if(CheckAttribute(chref, "chr_ai.hp_bottle.0")) {
		int iQueryIndex = 0;
		string sQueryIndex = ""+iQueryIndex;//строка длиной 1 символ === молния маккуин
		float ht = 0;
		while (CheckAttribute(chref, "chr_ai.hp_bottle."+sQueryIndex)) {
			ht += stf(chref.chr_ai.hp_bottle.(sQueryIndex));
			iQueryIndex++;
			sQueryIndex = ""+iQueryIndex;
		}
		ht = (ht + stf(chref.chr_ai.hp))/LAi_GetCharacterMaxHP(chref);
		if(ht > 1.0) {
				ht = 1.0;
		}
		arData.healthtemp = ht;
	}
	else {
		arData.healthtemp = 0.0;
	}
	
	if(CheckAttribute(chref, "chr_ai.swift")) {
		arData.energytemp = stf(chref.chr_ai.curen)/LAi_GetCharacterMaxEnergy(chref);
	}
	else if (CheckAttribute(chref, "chr_ai.FoodEnergy.0")) {
		iQueryIndex = 0;
		sQueryIndex = ""+iQueryIndex;//строка длиной 1 символ === молния маккуин
		ht = 0;
		while (CheckAttribute(chref, "chr_ai.FoodEnergy."+sQueryIndex)) {
			ht += stf(chref.chr_ai.FoodEnergy.(sQueryIndex));
			iQueryIndex++;
			sQueryIndex = ""+iQueryIndex;
		}
		ht = (ht + stf(chref.chr_ai.energy))/LAi_GetCharacterMaxEnergy(chref);
		if(ht > 1.0) {
				ht = 1.0;
		}
		arData.energytemp = ht;
	}
	else {
	 	arData.energytemp = 0.0;
	}

	arData.shootMax = LAi_GetCharacterChargeQuant(chref);
	arData.shootCur = LAi_GetCharacterChargeCur(chref);
	arData.gunprogress = LAi_GetGunChargeProgress(chref);
	if( CheckAttribute(chref,"FaceId") ) {
		if (sti(InterfaceStates.InterfaceSelection) != KRUGLYI) arData.texture = "battle_interface\portraits_csp\face_"+chref.FaceID+".tga";
		else arData.texture = "battle_interface\portraits\face_"+chref.FaceID+".tga";
		if( CheckAttribute(chref,"FaceUV") ) {
			arData.uv = chref.FaceUV;
		} else {
			arData.uv = "0.0,0.0,1.0,1.0";
		}
	} else {
		arData.texture = "battle_interface\two.dds";
		if( chrindex == 1 ) {
			arData.uv = "0.5,0.0,1.0,1.0";
		} else {
			arData.uv = "0.0,0.0,0.5,1.0";
		}
	}
}
