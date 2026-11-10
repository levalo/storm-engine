object objActivePerkShower;
int animPerkCnt = 0;	/*!< Кол-во анимированных перков (морских или на суше), используется для динамического добавления перков без "гвоздей" */
int PERK_READY_LEAD = 4; // LEO: за сколько секунд до конца отката пускать вспышку "скоро готов" (см. PerkFX.outrodur — длительность затухания)

// ===== ЦИФРОВЫЕ ТАЙМЕРЫ АКТИВНЫХ ПЕРКОВ (рядом с иконками) =====
// Места (слоты) под иконки статичны - двигаются не места, а перки между ними. На каждое место создаём
// ДВЕ textinfo-записи: зелёную (остаток действия) и красную (остаток отката), обе refreshable. Каждую секунду
// заполняем текстом нужную (по фазе), вторую - пустой строкой (пустые движок не рисует). Позиция/цвет фиксируются
// при FillTextInfoArray (инициализация интерфейса), поэтому записи создаём заранее в InitBattleInterface/BLI_SetObjectData.
int g_PerkTmrCountSea  = 0;
int g_PerkTmrCountLand = 0;

// Создать слоты таймеров под все возможные места иконок. tinfo = aref на <Interface>.textinfo, bSea - море/суша.
// Геометрия мест 1:1 повторяет движок (active_perk_shower.cpp RefreshShowPlaces) и InitActivePerkShower.
void PerkTimers_CreateSlots(ref obj, bool bSea)
{
	float fHtRatio = stf(Render.screen_y) / screenscaling;
	int rLeft   = sti(showWindow.right)  - RecalculateHIcon(makeint((48+132) * fHtRatio));
	int rTop    = RecalculateVIcon(makeint(500 * fHtRatio)); // LEO: совпадает с PosRect.top перков (опущены ниже под лог опыта)
	int rRight  = sti(showWindow.right)  - RecalculateHIcon(makeint(48 * fHtRatio));
	int rBottom = sti(showWindow.bottom) - RecalculateVIcon(makeint(28 * fHtRatio));
	int iconW   = RecalculateHIcon(makeint(48 * fHtRatio));
	int iconH   = RecalculateVIcon(makeint(48 * fHtRatio));
	int spaceH  = RecalculateHIcon(2);
	int spaceV  = RecalculateVIcon(2);

	int nHorzQ = (rRight - rLeft) / (iconW + spaceH); if (nHorzQ <= 0) nHorzQ = 1;
	int nVertQ = (rBottom - rTop) / (iconH + spaceV); if (nVertQ <= 0) nVertQ = 1;
	int total = nHorzQ * nVertQ;
	if (bSea) g_PerkTmrCountSea = total;
	else      g_PerkTmrCountLand = total;

	int ih, iv, idx, pr, pl, pt, cx, cy;
	string sA, sC;
	for (ih = 0; ih < nHorzQ; ih++)
	{
		for (iv = 0; iv < nVertQ; iv++)
		{
			idx = iv + ih * nVertQ;
			pr = rRight - ih * (iconW + spaceH);
			pl = pr - iconW;
			pt = rTop + iv * (iconH + spaceV);
			// текст СЛЕВА от иконки (в пустом промежутке) - иконки рисуются поверх textinfo и перекрыли бы число
			cx = pl - makeint(iconW * 0.30);          // центр числа чуть левее левого края иконки
			cy = pt + makeint(iconH * 0.32);          // по вертикали - на уровне иконки

			sA = "PtmrA" + idx;                        // действие - зелёный
			obj.textinfo.(sA).font = "interface_normal";
			obj.textinfo.(sA).scale = 1.0 * fHtRatio;
			obj.textinfo.(sA).color = argb(255, 90, 255, 90);
			obj.textinfo.(sA).shadow = 1;
			obj.textinfo.(sA).refreshable = 1;
			obj.textinfo.(sA).pos.x = cx;
			obj.textinfo.(sA).pos.y = cy;
			obj.textinfo.(sA).text = "";

			sC = "PtmrC" + idx;                        // откат - красный
			obj.textinfo.(sC).font = "interface_normal";
			obj.textinfo.(sC).scale = 1.0 * fHtRatio;
			obj.textinfo.(sC).color = argb(255, 255, 95, 95);
			obj.textinfo.(sC).shadow = 1;
			obj.textinfo.(sC).refreshable = 1;
			obj.textinfo.(sC).pos.x = cx;
			obj.textinfo.(sC).pos.y = cy;
			obj.textinfo.(sC).text = "";
		}
	}
}

// Посекундное обновление текста таймеров. Порядок перков по местам 1:1 как у движка (FillVIBuffers):
// группировка по текстуре, внутри - порядок в PerkList.list. Пустые места очищаем.
void PerkTimers_Refresh()
{
	if (!IsEntity(&objActivePerkShower)) return;
	bool bSea = bSeaActive && !bAbordageStarted;
	aref tinfo;
	int total;
	if (bSea)
	{
		if (!CheckAttribute(&BattleInterface, "textinfo")) return;
		makearef(tinfo, BattleInterface.textinfo);
		total = g_PerkTmrCountSea;
	}
	else
	{
		if (!CheckAttribute(&objLandInterface, "textinfo")) return;
		makearef(tinfo, objLandInterface.textinfo);
		total = g_PerkTmrCountLand;
	}
	if (total <= 0) return;

	int place = 0;
	if (CheckAttribute(&objActivePerkShower, "PerkList.list"))
	{
		aref arRoot, arPerk;
		makearef(arRoot, objActivePerkShower.PerkList.list);
		int nPerks = GetAttributesNum(arRoot);
		int j;
		string pn, aTxt, cTxt, slotA, slotC;
		string oType; int oIdx; bool onP; // LEO: разрешение владельца перка (ГГ или офицер)
		ref owner = pchar;
		// МЕСТО иконки = её ИНДЕКС В СПИСКЕ (порядок добавления): движок рисует icon[pi] в showPlace[pi]
		// (active_perk_shower.cpp FillVIBuffers). Группировки по текстуре в РАСКЛАДКЕ нет - только в батчинге.
		// Поэтому идём строго по порядку PerkList.list, иначе число прыгает (напр. на иконку ускорения R/TimeSpeed).
		for (j = 0; j < nPerks; j++)
		{
			if (place >= total) break;
			arPerk = GetAttributeN(arRoot, j);
			pn = GetAttributeName(arPerk);
			aTxt = "";
			cTxt = "";
			// LEO: перк может принадлежать ОФИЦЕРУ (плотник=ремонт и т.п.) — тогда .active/.delay сидят на офицере, не на pchar.
			//      Иконка рисуется при chrIdx==iOfficer, но число читалось только с pchar -> у офицерских перков пропадало.
			owner = pchar;
			onP = CheckAttribute(pchar, "perks.list." + pn + ".active");
			if (!onP) onP = CheckAttribute(pchar, "perks.list." + pn + ".delay");
			if (!onP)
			{
				if (CheckAttribute(&ChrPerksList, "list." + pn + ".OfficerType"))
				{
					oType = ChrPerksList.list.(pn).OfficerType;
					if (CheckAttribute(pchar, "Fellows.Passengers." + oType))
					{
						oIdx = sti(pchar.Fellows.Passengers.(oType));
						if (oIdx >= 0) owner = GetCharacter(oIdx);
					}
				}
			}
			if (CheckAttribute(owner, "perks.list." + pn + ".active") && sti(owner.perks.list.(pn).active) > 0)
				aTxt = "" + sti(owner.perks.list.(pn).active);
			else if (CheckAttribute(owner, "perks.list." + pn + ".delay") && sti(owner.perks.list.(pn).delay) > 0)
				cTxt = "" + sti(owner.perks.list.(pn).delay);
			slotA = "PtmrA" + place; // аксессор .(...) требует готовую строковую переменную, не инлайн-конкат
			slotC = "PtmrC" + place;
			tinfo.(slotA).text = aTxt;
			tinfo.(slotC).text = cTxt;
			place = place + 1;
		}
	}
	// очистить незанятые места (иконки исчезли / сдвинулись)
	int k;
	string slotAe, slotCe;
	for (k = place; k < total; k++)
	{
		slotAe = "PtmrA" + k;
		slotCe = "PtmrC" + k;
		tinfo.(slotAe).text = "";
		tinfo.(slotCe).text = "";
	}
}

#event_handler(EVENT_LOCATION_LOAD,"procLoadIntoNew");

void InitActivePerkShower()
{
    //#20200706-01
    float fHtRatio = stf(Render.screen_y) / screenscaling;
	objActivePerkShower.ShowParam.PosRect.left		= sti(showWindow.right) - RecalculateHIcon(makeint((48+132) * fHtRatio));
	objActivePerkShower.ShowParam.PosRect.top		= RecalculateVIcon(makeint(500* fHtRatio)); // LEO: опущены ниже (было 445) - освободить место логу опыта под навигатором
	objActivePerkShower.ShowParam.PosRect.right		= sti(showWindow.right) - RecalculateHIcon(makeint(48* fHtRatio));
	objActivePerkShower.ShowParam.PosRect.bottom	= sti(showWindow.bottom) - RecalculateVIcon(makeint(28* fHtRatio));
	objActivePerkShower.ShowParam.IconSize.horz		= RecalculateHIcon(makeint(48* fHtRatio));
	objActivePerkShower.ShowParam.IconSize.vert		= RecalculateVIcon(makeint(48* fHtRatio));
	objActivePerkShower.ShowParam.IconSpace.horz	= RecalculateHIcon(2);
	objActivePerkShower.ShowParam.IconSpace.vert	= RecalculateVIcon(2);
}

void procLoadIntoNew()
{
	UnloadActivePerkShower();
	SetEventHandler("frame","LoadActivePerkShower",1);
}

void LoadActivePerkShower()
{
	DelEventHandler("frame","LoadActivePerkShower");

	DeleteAttribute(&objActivePerkShower,"PerkList.list");
	DeleteAttribute(&objActivePerkShower,"Textures");

	// LEO: тюнинг FX иконок перков (длительности/цвета) — правится ТУТ, без пересборки движка
	objActivePerkShower.PerkFX.introdur = 0.6;                       // сек: длительность вспышки на активации
	objActivePerkShower.PerkFX.shakedur = 0.5;                       // сек: длительность подпрыгивания
	objActivePerkShower.PerkFX.shakeamp = 4.0;                       // px: амплитуда подпрыгивания
	objActivePerkShower.PerkFX.introcolor = argb(110, 80, 220, 80); // вспышка зелёная, тает к нейтралу (альфа = сила)
	objActivePerkShower.PerkFX.maskcolor  = argb(150, 8, 8, 14);     // маска отката/действия: тёмная полупрозрачная
	objActivePerkShower.PerkFX.outrodur   = 3.5;                     // сек: длительность вспышки "скоро готов" (затухает за это время до готовности)
	objActivePerkShower.PerkFX.outrocolor = argb(180, 100, 255, 100);// вспышка "скоро готов": ярко-зелёная, тает к нейтралу

	// информация о текстурах
	if(bSeaActive && !bAbordageStarted)
	{	// морская часть
		if(InterfaceStates.AltIntIcons) objActivePerkShower.Textures.t0.file = "battle_interface\list_icons_Konshud.dds";
		else objActivePerkShower.Textures.t0.file = "battle_interface\list_icons.dds";
		objActivePerkShower.Textures.t0.horz = 16;
		objActivePerkShower.Textures.t0.vert = 8;
		/* Добавляем анимированные перки для моря */
		markPerkFx("ImmediateReload", true);
		markPerkFx("LightRepair", true);
		markPerkFx("InstantRepair", true);
		markPerkFx("Turn180", true);
	}
	else
	{	// земная часть
		if(InterfaceStates.AltIntIcons) objActivePerkShower.Textures.t0.file = "battle_interface\LandCommands_Konshud.dds";
		else objActivePerkShower.Textures.t0.file = "battle_interface\LandCommands.dds";
		objActivePerkShower.Textures.t0.horz = 16;
		objActivePerkShower.Textures.t0.vert = 4;
		/* Добавляем анимированные перки для суши */
		markPerkFx("Rush", false);
	}

	aref arPerksRoot,arPerk;
	makearef(arPerksRoot,pchar.perks.list);
	int perksQ = GetAttributesNum(arPerksRoot);

	string stmp;
	int idx = 0;
	for(int j=0; j<perksQ; j++)
	{
		arPerk = GetAttributeN(arPerksRoot,j);
		if( CheckAttribute(arPerk,"delay") )
		{
			if( CheckAttribute(arPerk,"active") )
			{
				string tmpStr = GetAttributeName(arPerk);
				/* Проверяем переход между сушей и морем */
				bool seaState = sti(ChrPerksList.list.(tmpStr).seaPerk) && (bSeaActive) && (!bSeaReloadStarted);
				bool landState = (!sti(ChrPerksList.list.(tmpStr).seaPerk)) && (!bSeaActive) && (bSeaReloadStarted);
				if(seaState || landState)
				{
					AddAndUpdatePerkIcon(GetAttributeName(arPerk), GetPerkPictureIndex(GetAttributeName(arPerk))); // LEO: переподхват на статичной ячейке (маска-FX)
				}
				else
				{
					/* Перешли с суши на море или наоборот и нужно удалить перк с экрана */
					if(CheckAttribute(&ChrPerksList, "list." + tmpStr + ".UseAnimation"))
					{
						DelPerkFromActiveList(tmpStr);
					}
				}
			}
		}
	}

	CreateEntity(&objActivePerkShower,"ActivePerkShower");
	if(bSeaActive && !bAbordageStarted)
	{	// морская часть
		LayerAddObject(SEA_EXECUTE,&objActivePerkShower,-1);
		LayerAddObject(SEA_REALIZE,&objActivePerkShower,-1);
	}
	else
	{
		LayerAddObject(EXECUTE,&objActivePerkShower,-1);
		LayerAddObject(REALIZE,&objActivePerkShower,-1);
	}
}

// LEO: лёгкая регистрация перка под маску-FX (вместо addAnimationToPerk): иконка из основного атласа
// (GetPerkTextureName/GetPerkPictureIndex), спрайт-атлас не нужен. UseAnimation/seaPerk оставляем — жизненный цикл (висит весь актив+откат) + ветки sea/land.
void markPerkFx(string perkID, bool seaPerk)
{
	ChrPerksList.list.(perkID).UseAnimation = true;
	ChrPerksList.list.(perkID).seaPerk = seaPerk;
}

/*!
 * \brief Добавить поддержку анимации для перка. Так же необходимо указать пути к атласам в функции "GetPerkTextureName" или реализовать
 * возврат свойства objActivePerkShower.Textures.tx.file в зависимости от перка
 * \param perkID идентификатор перка
 * \param perkIconPath путь к атласу иконок
 * \param perkAltIconPath путь к атласу иконок альтернативного интерфейса
 * \param perkIconCnt Количество иконок в файле .dds для анимации перка, необходимо для корректного вызова обновления иконки перка в perks.c
 * \param horzCnt кол-во иконок в атласе по горизонтали
 * \param vertCnt кол-во иконок в атласе по вертикали
 * \param seaPerk тип перка, true - морской, false - земной. Для фикса подмены перков между переходами локаций
 */
void addAnimationToPerk(string perkID, string perkIconPath, string perkAltIconPath, int perkIconCnt, int horzCnt, int vertCnt, bool seaPerk)
{
	int tmpCnt = animPerkCnt + 1;
	for (int i = 0; i < tmpCnt; i++)
	{
		if(!CheckAttribute(&objActivePerkShower, "Textures.t" + its(i)))
		{
			string tmpStr = "t" + its(i);
			if(InterfaceStates.AltIntIcons) objActivePerkShower.Textures.(tmpStr).file = perkAltIconPath;
			else objActivePerkShower.Textures.(tmpStr).file = perkIconPath;
			objActivePerkShower.Textures.(tmpStr).horz = horzCnt;
			objActivePerkShower.Textures.(tmpStr).vert = vertCnt;
			/* Флаг поддержки анимации использования и отката перка */
			ChrPerksList.list.(perkID).UseAnimation = true;
			/* Кол-во иконок перка в атласе */
			ChrPerksList.list.(perkID).UseAnimationIconCnt = perkIconCnt;
			/* Число секунд на один кадр анимации. Используется для отката, время которого больше чем кол-во иконок */
			ChrPerksList.list.(perkID).FPS = its(((sti(ChrPerksList.list.(perkID).TimeDelay) - sti(ChrPerksList.list.(perkID).TimeDuration)) / sti(ChrPerksList.list.(perkID).UseAnimationIconCnt)));
			/* Номер анимированного перка. Используется для поиска атласа перка */
			ChrPerksList.list.(perkID).AnimPerkCnt = i;
			ChrPerksList.list.(perkID).seaPerk = seaPerk;
			animPerkCnt = animPerkCnt + 1;
			break;
		}
		tmpCnt = tmpCnt + 1;
	}
}

void UnloadActivePerkShower()
{
	DeleteClass(&objActivePerkShower);
	DeleteAttribute(&objActivePerkShower,"PerkList");
}

bool IsPerkIntoList(string perkID)
{
	return CheckAttribute(&objActivePerkShower,"PerkList.list."+perkID);
}

int GetPerkPictureIndex(string perkName)
{
	switch(perkName)
	{
		case "TimeSpeed":
	        if(bSeaActive && !bAbordageStarted)
			{
				return 59;
			}
			else
			{
			    return 15;
			}
		break;
		case "Sink":			return 43; break;
		case "Repair":			return 55; break;
		// boal зачем же так игру кастрировать? грустно, однако :( -->
		case "LightRepair":		return 54; break;
		// boal <--
		// LEO: морские перки маска-FX — ячейки основного атласа list_icons (ряд 3): перезарядка/починка/разворот
		case "ImmediateReload":	return 53; break;
		case "InstantRepair":	return 55; break;
		case "Turn180":			return 56; break;
		// LEO: берсерк (Rush) — LandCommands idx 28 (разъярённое лицо на синем фоне)
		case "Rush":			return 28; break;
	}
	/* Первая текстура у анимированных перрков всегда полностью цветная (индекс 0) */
	if(CheckAttribute(&objActivePerkShower, "PerkList.list."+(perkName)) && CheckAttribute(&ChrPerksList, "list." + perkName + ".UseAnimation"))
	{
		return 0;
	}
	trace("WARNING!!! Perk name - "+perkName+" hav`t picture");
	return 0;
}

string GetPerkTextureName(string perkName)
{
	if(InterfaceStates.AltIntIcons)
	{
		switch(perkName)
		{
			case "TimeSpeed":
				if(bSeaActive && !bAbordageStarted)
				{
					return "battle_interface\list_icons_Konshud.dds";
				}
				else
				{
					return "battle_interface\LandCommands_Konshud.dds";
				}
			break;
			case "Sink":			return "battle_interface\list_icons_Konshud.dds"; break;
			case "Repair":			return "battle_interface\list_icons_Konshud.dds"; break;
			case "InstantBoarding":	return "battle_interface\list_icons_Konshud.dds"; break;
			case "LightRepair":		return "battle_interface\list_icons_Konshud.dds"; break;
			case "ImmediateReload":	return "battle_interface\list_icons_Konshud.dds"; break;
			case "InstantRepair":	return "battle_interface\list_icons_Konshud.dds"; break;
			case "Turn180":	return "battle_interface\list_icons_Konshud.dds"; break;
			case "Rush":	return "battle_interface\LandCommands_Konshud.dds"; break;
		}
	}
	else
	{
		switch(perkName)
		{
			case "TimeSpeed":
				if(bSeaActive && !bAbordageStarted)
				{
					return "battle_interface\list_icons.dds";
				}
				else
				{
					return "battle_interface\LandCommands.dds";
				}
			break;
			case "Sink":			return "battle_interface\list_icons.dds"; break;
			case "Repair":			return "battle_interface\list_icons.dds"; break;
			case "InstantBoarding":	return "battle_interface\list_icons.dds"; break;
			case "LightRepair":		return "battle_interface\list_icons.dds"; break;
			case "ImmediateReload":	return "battle_interface\list_icons.dds"; break;
			case "InstantRepair":	return "battle_interface\list_icons.dds"; break;
			case "Turn180":	return "battle_interface\list_icons.dds"; break;
			case "Rush":	return "battle_interface\LandCommands.dds"; break;
		}
	}
	/* У анимированных перков путь к атласу берем не прибитый гвоздями а тот, который задали выше */
	if(CheckAttribute(&objActivePerkShower, "PerkList.list."+(perkName)) && CheckAttribute(&ChrPerksList, "list." + perkName + ".UseAnimation") && CheckAttribute(&ChrPerksList, "list." + perkName + ".AnimPerkCnt"))
	{
		string tmpStr = "t" + its(ChrPerksList.list.(perkName).AnimPerkCnt);
		return objActivePerkShower.Textures.(tmpStr).file;
	}
	trace("WARNING!!! Perk name - "+perkName+" hav`t texture");
	return "";
}

int GetTextureIndex(string texName)
{
	aref arTexList,arCurTex;
	makearef(arTexList,objActivePerkShower.Textures);
	int i,q;

	q = GetAttributesNum(arTexList);
	for(i=0; i<q; i++)
	{
		arCurTex = GetAttributeN(arTexList,i);
		if(arCurTex.file == texName) return i;
	}
	trace("WARNING!!! Texture name - "+texName+" hav`t describe");
	return -1;
}

/*!
 * \brief Отображает иконку активного перка в правую часть экрана
 * \param perkID идентификатор перка
 */
// LEO: послать движку FX-состояние иконки перка. fill 0..1 = доля светлой части (тень снизу растёт при fill->0);
// intro=true — вспышка+шейк при появлении (активация); outro=true — вспышка "скоро готов" в конце отката.
// Маска/вспышки рисуются в active_perk_shower.cpp (переиспользуемый аниматор иконок).
void PerkFx_Update(string perkID, float fill, bool intro, bool outro)
{
	if( !IsEntity(&objActivePerkShower) ) return;
	aref arRoot, arCur;
	makearef(arRoot, objActivePerkShower.PerkList.list);
	if( !CheckAttribute(arRoot, perkID) ) return;
	makearef(arCur, arRoot.(perkID));
	arCur.fxfill = fill;
	if(intro) arCur.fxintro = 1;
	else      arCur.fxintro = 0;
	if(outro) arCur.fxoutro = 1;
	else      arCur.fxoutro = 0;
	SendMessage(&objActivePerkShower,"lsa",MSG_ACTIVE_PERK_LIST_REFRESH,"fx",arCur);
}

void AddPerkToActiveList(string perkID)
{
	if( !IsEntity(&objActivePerkShower) ) return;
	aref arRoot,arCur;
	makearef(arRoot,objActivePerkShower.PerkList.list);
	if( CheckAttribute(arRoot,perkID) ) return;

	makearef(arCur,arRoot.(perkID));
	arCur.texture = GetTextureIndex(GetPerkTextureName(perkID));
	arCur.pic_idx = GetPerkPictureIndex(perkID);
	/* Начальная инициализация маркера иконок для движка, если подразумевается их анимация */
	arCur.old_texture = arCur.texture;
	arCur.old_pic_idx = arCur.pic_idx;
	arCur.start_pic_idx = arCur.pic_idx;
	SendMessage(&objActivePerkShower,"lsa",MSG_ACTIVE_PERK_LIST_REFRESH,"add",arCur);
	PerkTimers_Refresh();
	// LEO: вспышка (intro) только для FX-перков (UseAnimation) — исключает TimeSpeed/песочные часы и прочие не-наши иконки
	if(CheckAttribute(&ChrPerksList, "list." + perkID + ".UseAnimation"))
		PerkFx_Update(perkID, 1.0, true, false);
}

void DelPerkFromActiveList(string perkID)
{
	aref arRoot,arCur;
	makearef(arRoot,objActivePerkShower.PerkList.list);
	if( !CheckAttribute(arRoot,perkID) ) return;

	makearef(arCur,arRoot.(perkID));
	/* Костыль для возвращения иконке родного айди для корректного удаления движком, иначе он не найдет её в своем списке */
	if(perkID != "TimeSpeed")
	{
		UpdatePerkIcon(perkID, arCur.start_pic_idx);
	}
	SendMessage(&objActivePerkShower,"lsa",MSG_ACTIVE_PERK_LIST_REFRESH,"del",arCur);
	DeleteAttribute(arRoot,perkID);
	PerkTimers_Refresh();
}

/*!
 * \brief Обновляет иконку перка. Используется для отрисовки анимации времени отката перка
 * \param perkID: string строка идентификатора перка, например "ImmediateReload"
 * \param iconID: идентификатор иконки в массиве текстур, следите чтобы кол-во
 * иконок в файле соответствовало iconID
 */
void UpdatePerkIcon(string perkID, int iconID)
{
	aref arRoot,arCur;
	makearef(arRoot,objActivePerkShower.PerkList.list);
	if( !CheckAttribute(arRoot,perkID) ) return;
	makearef(arCur,arRoot.(perkID));
	/* Путь (постоянный) и айди новой текстуры для анимации */
	arCur.new_texture = GetTextureIndex(GetPerkTextureName(perkID));
	arCur.new_pic_idx = iconID;
	SendMessage(&objActivePerkShower,"lsa",MSG_ACTIVE_PERK_LIST_REFRESH,"upd",arCur);
	/* Обновляем маркеры поиска активных перков для движка */
	arCur.old_texture = arCur.new_texture;
	arCur.old_pic_idx = arCur.new_pic_idx;
}

/*!
 * \brief Добавить перк в список с указанием иконки.
 * Используется для установки нужной иконки прогресса после перезагрузки,
 * т.к. теряется вызов "AddPerkToActiveList" и иконка пропадает с экрана
 * \param perkID идентификатор перка
 * \param iconID номер иконки в атласе перка
 */
void AddAndUpdatePerkIcon(string perkID, int iconID)
{
	if( !IsEntity(&objActivePerkShower) ) return;
	aref arRoot,arCur;
	makearef(arRoot,objActivePerkShower.PerkList.list);
	if( CheckAttribute(arRoot,perkID) ) return;

	makearef(arCur,arRoot.(perkID));
	arCur.texture = GetTextureIndex(GetPerkTextureName(perkID));
	arCur.pic_idx = iconID;
	/* Начальная инициализация маркера иконок для движка, если подразумевается их анимация */
	arCur.old_texture = arCur.texture;
	arCur.old_pic_idx = arCur.pic_idx;
	arCur.start_pic_idx = arCur.pic_idx;
	SendMessage(&objActivePerkShower,"lsa",MSG_ACTIVE_PERK_LIST_REFRESH,"add",arCur);
	PerkTimers_Refresh();
}

/*!
 * \brief Возвращает текущий кадр иконки перка. Используется для анимированных перков
 * \param perkID: string строка идентификатора перка, например "ImmediateReload"
 * \return int номер кадра из .dds для анимированных перков
 */
int getPerkCurrentIconID(string perkID)
{
	aref arRoot,arCur;
	makearef(arRoot,objActivePerkShower.PerkList.list);
	if( !CheckAttribute(arRoot,perkID) ) return 0;
	makearef(arCur,arRoot.(perkID));
	return sti(arCur.old_pic_idx);
}

/*!
 * \brief Возвращает наличие иконки перка на экране.
 * Используется для установки нужной иконки прогресса после перезагрузки
 * \param perkID идентификатор перка
 * \return true перк есть на экране (перезагрузки не было)
 * \return false перка на экране нет (была перезагрузка)
 */
bool isPerkInActiveList(string perkID)
{
	return CheckAttribute(&objActivePerkShower, "PerkList.list."+(perkID));
}

/*!
 * \brief Возвращает отношение кадров к времени действия перка,
 * т.е. сколько секунд приходится на один кадр (процесс обработки
 * перков запускается раз в секунду)
 * \param perkID идентификатор перка
 * \return int число секунд на один кадр
 */
int getAnimFpsCnt(string perkID)
{
	return sti(ChrPerksList.list.(perkID).FPS);
}
