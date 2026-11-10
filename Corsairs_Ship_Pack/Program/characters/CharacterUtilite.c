#define FELLOWTRAVEL_NO			0
#define FELLOWTRAVEL_CAPTIVE	1
#define FELLOWTRAVEL_PASSENGER	2
#define FELLOWTRAVEL_OFFICER	3
#define FELLOWTRAVEL_COMPANION	4

#define EVENT_CHANGE_OFFICERS	"EvntChangeOfficers"
#define EVENT_CHANGE_COMPANIONS	"EvntChangeCompanions"

#define MAX_ITEM_TAKE	5000

#define MSGICON_ACTIVE_TIME 10
#define MSGICON_LEVELUP	0
#define MSGICON_LOGBOOK	1
#define MSGICON_GETITEM	2

//Boyer add
#define GUN_SPEED_BASE 10.0
#define GUN_MIN_WT 0.75
#define GUN_MAX_WT 0.5
/* Флаг показа сообщения "добавлено/Потрачено" при вызове AddMoneyToCharacter. Используется в азартных играх, чтобы не спамить на каждый розыгрыш сообщениями */
bool showMoneyLog_default = true;

//Boyer add
int MAX_NUM_FIGHTERS = MOD_OFFICERS_RATE; // Range from 3 to 8...or 10 is the most supported by battle_mansign, but only 6 display on
// screen, given heights of icons and real estate available.
#event_handler("evnt_MsgIconTick","proc_MsgIconTick");

bool GetShipRemovable(ref _refCharacter)
{
	if( CheckAttribute(_refCharacter,"ShipRemovable") && sti(_refCharacter.ShipRemovable) == false )
	{
		return false;
	}
	return true;
}

bool GetShipRemovableEx(ref _refCharacter)
{
	if(GetShipRemovable(_refCharacter) == false && _refCharacter.id != pchar.id)
	{
		return false;
	}
	return true;
}

void SetShipRemovable(ref _refCharacter, bool bRemovable)
{
	if(bRemovable)
	{
		DeleteAttribute(_refCharacter,"ShipRemovable");
	}
	else
	{
		_refCharacter.ShipRemovable = false;
	}
}

//ugeen --> проверка, является ли персонаж глав.героем
bool IsMainCharacter(ref chr)
{
	if(CheckAttribute(chr,"chr_ai.type") && chr.chr_ai.type == LAI_TYPE_PLAYER) return true;
	if(CheckAttribute(chr,"index") && sti(chr.index) == GetMainCharacterIndex()) return true;
	return false;
}
// <-- ugeen

//
bool CharacterIsDead(ref _refCharacter)
{
	return LAi_IsDead(_refCharacter);
}

bool IsCompanion(ref _refCharacter)
{
	int findIdx = 0;

	if (CheckAttribute(_refCharacter,"index"))
	{
   		findIdx = sti(_refCharacter.index);
	}
	
	if (IsCompanionTravel(_refCharacter)) return true;
	
	ref mc = GetMainCharacter();
	for(int i=0; i<COMPANION_MAX; i++)
	{
		if(GetCompanionIndex(mc,i)==findIdx) return true;
	}
	return false;
}

bool IsCompanionTravel(ref _refCharacter)
{
	int iTemp;
	string attr;
	for(iTemp=1; iTemp<=3; iTemp++)
	{
		attr = "Companion" + iTemp;
		if (CheckAttribute(PChar,"CompanionTravel."+(attr)+".ID"))
		{
			if (PChar.CompanionTravel.(attr).ID == _refCharacter.ID)
			{
				return true;
			}
		}
	}
	return false;
}

bool IsOfficer(ref _refCharacter)
{
	int findIdx = sti(_refCharacter.index);
	ref mc = GetMainCharacter();
	for(int i=0; i<=MAX_NUM_FIGHTERS; i++)
	{
		if(GetOfficersIndex(mc,i)==findIdx) return true;
	}
	return false;
}

void SetCharacterRemovable(ref _refCharacter,bool removable)
{
	if(removable) DeleteAttribute(_refCharacter,"NonRemovable");
	else _refCharacter.NonRemovable = true;
}

bool GetRemovable(ref _refCharacter)
{
	if( CheckAttribute(_refCharacter,"NonRemovable") ) return !sti(_refCharacter.NonRemovable);
	return true;
}

// Cargo utilites
//------------------------------------------
int GetCargoLoad(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Cargo.Load")) return 0;
	int iLoad = sti(_refCharacter.Ship.Cargo.Load);
	return iLoad;
}

int GetCargoLoadEx(ref _refCharacter, int addGoods, int iGoods)
{
	int iGoodsQ = addGoods;
	if(iGoodsQ < 0)
	{
		iGoodsQ = -iGoodsQ;
	}
	iGoodsQ = GetGoodWeightByType(iGoods, iGoodsQ);//addGoods / sti(Goods[iGoods].units);

	int iLoad;

	if(addGoods < 0)
	{
		iLoad = GetCargoLoad(_refCharacter) - iGoodsQ;
	}
	else
	{
		iLoad = GetCargoLoad(_refCharacter) + iGoodsQ;
	}

	return iLoad;
}

int RecalculateCargoLoad(ref _refCharacter)
{
	int loadSpace = 0;
	// boal 27/07/06 учет орудий на борту -->
	if (CheckAttribute(_refCharacter,"Ship.Cannons") && sti(_refCharacter.Ship.Cannons.Type) != CANNON_TYPE_NONECANNON)
	{
		ref Cannon = GetCannonByType(sti(_refCharacter.Ship.Cannons.Type));
		loadSpace = GetCannonsNum(_refCharacter) * sti(Cannon.Weight);
	}
	// учет орудий на борту <--
	// ugeen --> учет веса экипажа (1 тушка члена экипажа весит 1 ц.)
	if (bSailorsWeight)
	{
		loadSpace = loadSpace + GetCrewQuantity(_refCharacter);
	}
	// <-- учет веса экипажа
	for(int i=0; i<GOODS_QUANTITY; i++)
	{
		loadSpace = loadSpace + GetGoodWeightByType(i,GetCargoGoods(_refCharacter,i));
	}
	_refCharacter.Ship.Cargo.Load = loadSpace;
	return loadSpace;
}

int GetCargoFreeSpace(ref _refCharacter)
{
	int freeSpace = GetCargoMaxSpace(_refCharacter) - GetCargoLoad(_refCharacter);
	if (freeSpace < 0) freeSpace = 0;  // fix
	return freeSpace;
}

int GetCargoSquadronFreeSpace(ref _refCharacter)
{
	int freeSpace = GetCargoMaxSpace(_refCharacter) - GetCargoLoad(_refCharacter);
	int i, cn;
	ref chref;
	for(i=1; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
  		if(cn != -1 && GetRemovable(&Characters[cn]))
		{
			chref = GetCharacter(cn);
			freeSpace += GetCargoMaxSpace(chref) - GetCargoLoad(chref);
		}
	}
	if (freeSpace < 0) freeSpace = 0;  // fix
	return freeSpace;
}

int GetCargoMaxSpace(ref _refCharacter)
{
	if( !CheckAttribute(_refCharacter,"Ship.Type") ) return 0;
	int _ShipType = sti(_refCharacter.Ship.Type);
	if( _ShipType==SHIP_NOTUSED )
		return 0;
	return sti(RealShips[_ShipType].Capacity);
}

// LEO: суммарный трюм эскадры - пара к GetCargoSquadronFreeSpace, чтобы показывать «свободно/всего»
//   по всем кораблям, а не по одному флагману.
int GetCargoSquadronMaxSpace(ref _refCharacter)
{
	int maxSpace = GetCargoMaxSpace(_refCharacter);
	int i, cn;
	for(i=1; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if(cn != -1 && GetRemovable(&Characters[cn]))
		{
			maxSpace += GetCargoMaxSpace(&Characters[cn]);
		}
	}
	return maxSpace;
}

int GetCharacterFreeSpace(ref _refCharacter,int _Goods)
{
	int g = GetGoodQuantityByWeight( _Goods, GetCargoFreeSpace(_refCharacter) );
	if (g < 0) g = 0; // fix
	return g;
}

int GetSquadronFreeSpace(ref _refCharacter,int _Goods)
{
	float weight = stf(Goods[_Goods].weight);
	if(weight==0.0) weight = 0.00001;
	int unitQ = sti(Goods[_Goods].Units);

	int retVal = unitQ * (GetCargoFreeSpace(_refCharacter)/weight);
	int i,cn;
	ref chref;
	for(i=1; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
  		if(cn!=-1 && GetRemovable(&Characters[cn]))//fix грузим токо своим
		{
			chref = GetCharacter(cn);
				retVal = retVal + unitQ*(GetCargoFreeSpace(chref)/weight);
		}
	}
	if (retVal < 0) retVal = 0; // fix
	return retVal;
}

int GetSquadronCrew(ref _refCharacter)
{
	int i,cn;
	ref chref;
	int retVal = GetCrewQuantity(_refCharacter);
	for(i=1; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if(cn!=-1 && GetRemovable(&Characters[cn]))
		{
			chref = GetCharacter(cn);
			retVal += GetCrewQuantity(chref);
		}
	}
	return retVal;
}

int GetCargoGoods(ref _refCharacter,int _Goods)
{
	string goodsName = Goods[_Goods].name;
	if(!CheckAttribute(_refCharacter,"Ship.Cargo.Goods."+goodsName))
		return 0;
	return sti(_refCharacter.Ship.Cargo.Goods.(goodsName));
}

int GetSquadronGoods(ref _refCharacter,int _Goods)
{
	int i,cn;
	ref chref;
	int retVal = GetCargoGoods(_refCharacter,_Goods);
	for(i=1; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if(cn!=-1 && GetRemovable(&Characters[cn]))//fix грузим токо своим
		{
			chref = GetCharacter(cn);
			if( GetShipRemovableEx(chref) )
			{
				retVal = retVal + GetCargoGoods(chref,_Goods);
			}
		}
	}
	return retVal;
}

int GetSquadronNeededGoods(ref _refCharacter,int _Goods)
{
	int i,cn;
	ref chref;
	ref rGood = &Goods[_Goods];
	string sGood = rGood.name;
	int retVal = 0;
	if (CheckAttribute(_refCharacter, "TransferGoods.G." + sGood)) retVal = makeint(_refCharacter.TransferGoods.G.(sGood)); else _refCharacter.TransferGoods.G.(sGood) = 0;
	for(i=1; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if(cn!=-1 && GetRemovable(&Characters[cn]))//fix грузим токо своим
		{
			chref = GetCharacter(cn);
			if( GetShipRemovableEx(chref) )
			{
				if (CheckAttribute(chref, "TransferGoods.G." + sGood)) retVal += makeint(chref.TransferGoods.G.(sGood)); else chref.TransferGoods.G.(sGood) = 0;
			}
		}
	}
	return retVal;
}

void SetCharacterGoods(ref _refCharacter,int _Goods,int _Quantity)
{
	string goodsName = Goods[_Goods].name;
	_refCharacter.Ship.Cargo.Goods.(goodsName) = _Quantity;
	int curLoad = RecalculateCargoLoad(_refCharacter);
	int maxLoad = GetCargoMaxSpace(_refCharacter);
	if(curLoad>maxLoad)
	{
		Trace("ERROR! Cargo space overup (character=" + _refCharacter.index + ",Quantity=" + _Quantity + ")");
	}
}

// boal -->
int RemoveCharacterGoodsSelf(ref _refCharacter,int _Goods,int _Quantity)
{
	int    curQuantity;
	string goodsName = Goods[_Goods].name;

	curQuantity = sti( _refCharacter.Ship.Cargo.Goods.(goodsName) );
	if (curQuantity>=_Quantity)
	{
		_refCharacter.Ship.Cargo.Goods.(goodsName) = curQuantity - _Quantity;
		RecalculateCargoLoad(_refCharacter);
		return true;
	}
	_refCharacter.Ship.Cargo.Goods.(goodsName) = 0;
	RecalculateCargoLoad(_refCharacter);
	return false;
}
// доработал метод, теперь возвращает сколько взял
int AddCharacterGoodsSimple(aref aCharacter, int iGood, int iQuantity)
{
	string sGoodName = Goods[iGood].name;
	int    freeQuantity;

	freeQuantity = GetGoodQuantityByWeight(iGood, GetCargoFreeSpace(aCharacter));
	if (freeQuantity < 0) freeQuantity = 0; //fix
	if (freeQuantity > iQuantity)
	{
		freeQuantity = iQuantity;
	}
	aCharacter.Ship.Cargo.Goods.(sGoodName) = sti(aCharacter.Ship.Cargo.Goods.(sGoodName)) + freeQuantity;
	RecalculateCargoLoad(aCharacter);
	return freeQuantity;
}
// boal <--

int AddCharacterGoods(ref _refCharacter,int _Goods,int _Quantity)
{
	int i,cn,freeQuantity;
	string goodsName = Goods[_Goods].name;

	for (i=0; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if (cn!=-1 && GetRemovable(&Characters[cn]))//fix грузим токо своим
		{
			freeQuantity = GetGoodQuantityByWeight( _Goods, GetCargoFreeSpace(&Characters[cn]) );
			if(freeQuantity>=_Quantity)
			{
				Characters[cn].Ship.Cargo.Goods.(goodsName) = sti(Characters[cn].Ship.Cargo.Goods.(goodsName)) + _Quantity;
				RecalculateCargoLoad(&Characters[cn]);
				return true;
			}
			Characters[cn].Ship.Cargo.Goods.(goodsName) = sti(Characters[cn].Ship.Cargo.Goods.(goodsName)) + freeQuantity;
			_Quantity = _Quantity - freeQuantity;
			RecalculateCargoLoad(&Characters[cn]);
		}
	}
	Trace("Overup cargo space on "+_Quantity + " id = " + _refCharacter.id);
	return false;
}

int RemoveCharacterGoods(ref _refCharacter,int _Goods,int _Quantity)
{
	int i,cn,curQuantity;
	string goodsName = Goods[_Goods].name;

	for(i=0; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if (cn!=-1 && GetRemovable(&Characters[cn]))//fix грузим токо своим
		{
            if (CheckAttribute(&Characters[cn], "Ship.Cargo.Goods."+goodsName)) // boal fix 230804
            {
                curQuantity = sti( Characters[cn].Ship.Cargo.Goods.(goodsName) );
    			if(curQuantity>=_Quantity)
    			{
    				Characters[cn].Ship.Cargo.Goods.(goodsName) = curQuantity - _Quantity;
    				RecalculateCargoLoad(&Characters[cn]);
    				return true;
    			}
    			Characters[cn].Ship.Cargo.Goods.(goodsName) = 0;
    			_Quantity = _Quantity - curQuantity;
    			RecalculateCargoLoad(&Characters[cn]);
			}
			else
			{
                if (MOD_BETTATESTMODE == "On") Log_TestInfo("Проверка (не критично): RemoveCharacterGoods нет груза для characterID = "+ Characters[cn].id);
			}
		}
	}
	Trace("Overup cargo space on "+_Quantity);
	return false;
}
// Cannons utilite
int GetCaracterShipCannonsType(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Cannons.Type")) return CANNON_TYPE_NONECANNON;
	return sti(_refCharacter.Ship.Cannons.Type);
}
int GetCannonQuantity(ref refCharacter)
{
	int nShipType = GetCharacterShipType(refCharacter);
	if(nShipType==SHIP_NOTUSED) return 0;
	ref rShip = GetRealShip(nShipType);
	return sti(rShip.CannonsQuantity);
}

int GetIntactCannonQuantity(ref refCharacter)
{
	int nShipType = GetCharacterShipType(refCharacter);
	if(nShipType==SHIP_NOTUSED) return 0;
	ref refBaseShip = GetRealShip(nShipType);

	int canQ = GetBortIntactCannonsNum(refCharacter, "fcannon", sti(refBaseShip.fcannon)) + GetBortIntactCannonsNum(refCharacter, "bcannon", sti(refBaseShip.bcannon)) + GetBortIntactCannonsNum(refCharacter, "lcannon", sti(refBaseShip.lcannon)) + GetBortIntactCannonsNum(refCharacter, "rcannon", sti(refBaseShip.rcannon));
	return canQ;
}

int GetMaximumCaliber(ref refCharacter)
{
	int nShipType = GetCharacterShipType(refCharacter);
	if(nShipType==SHIP_NOTUSED) return 0;
	ref rShip = GetRealShip(nShipType);
	return sti(rShip.MaxCaliber);
}

// Ship utilite
int GetCharacterShipType(ref _refCharacter)
{
	if(CheckAttribute(_refCharacter,"Ship.Type"))
	{
		int iShipType = sti(_refCharacter.Ship.Type);
		if(iShipType != SHIP_NOTUSED)
		{
            return iShipType;
		}
	}
	return SHIP_NOTUSED;
}
int GetCharacterShipHP(ref _refCharacter)
{
	int nShipType = GetCharacterShipType(_refCharacter);
	if(nShipType==SHIP_NOTUSED) return 0;
	return sti(RealShips[nShipType].HP);
}
int GetCurrentShipHP(ref _refCharacter)
{
	if( CheckAttribute(_refCharacter,"ship.hp") ) return sti(_refCharacter.ship.hp);
	return 0;
}
float GetCharacterShipSP(ref _refCharacter)
{
	int nShipType = GetCharacterShipType(_refCharacter);
	if(nShipType==SHIP_NOTUSED) return 0.0;
	return stf(RealShips[nShipType].SP);
}
string GetShipTypeName(ref _refCharacter)
{
	int nShipType = GetCharacterShipType(_refCharacter);
	if(nShipType==SHIP_NOTUSED)
	{
		return SHIP_NOTUSED_TYPE_NAME;
	}

	return ShipsTypes[sti(RealShips[nShipType].basetype)].name;
}
int GetCharacterShipClass(ref _refCharacter)
{
	int nShipType = GetCharacterShipType(_refCharacter);
	if( nShipType==SHIP_NOTUSED ) return 7; // -1 неправильно, иначе сравнение врет, нет кораля - это лодка
	return sti(RealShips[nShipType].Class);
}
int GetMaxCrewQuantity(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Type")) return 0;
	int shipType = sti(_refCharacter.Ship.Type);
	if(shipType<0) return 0;
    if(shipType>=REAL_SHIPS_QUANTITY) return 0;
	return sti(RealShips[shipType].MaxCrew);
}
//boal optimal crew
int GetOptCrewQuantity(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Type")) return 0;
	int shipType = sti(_refCharacter.Ship.Type);
	if(shipType<0) return 0;
	if(shipType>=REAL_SHIPS_QUANTITY) return 0;
	return sti(RealShips[shipType].OptCrew);
}

int GetMinCrewQuantity(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Type")) return 0;
	int shipType = sti(_refCharacter.Ship.Type);
	if(shipType<0) return 0;
	if(shipType>=REAL_SHIPS_QUANTITY) return 0;
	return sti(RealShips[shipType].MinCrew);
}
int GetFreeCrewQuantity(ref _refCharacter)
{
	// LEO: раненые (Ship.Crew.wounded) занимают места на борту - вычитаем их из свободных слотов, чтобы наём/добор
	// не позволял превысить вместимость, когда раненые выздоровеют (актив + раненые не должны быть > Max).
	int iFree = GetMaxCrewQuantity(_refCharacter) - GetCrewQuantity(_refCharacter) - GetWoundedQuantity(_refCharacter);
	if(iFree < 0) iFree = 0;
	return iFree;
}
int GetFreePartyCrewQuantity(ref _refCharacter)
{
	int cn;
	int sumCrew = 0;
	for(int i=0; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if(cn!=-1)
		{
			sumCrew = sumCrew + GetFreeCrewQuantity(GetCharacter(cn));
		}
	}
	return sumCrew;
}
int GetCrewQuantity(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Crew.Quantity")) return 0;
	if (sti(_refCharacter.Ship.Crew.Quantity) < 0) _refCharacter.Ship.Crew.Quantity = 0; // boal FIX 21.04.05

	return sti(_refCharacter.Ship.Crew.Quantity);
}
int SetCrewQuantity(ref _refCharacter,int num)
{
	int maxCrew = GetMaxCrewQuantity(_refCharacter);
	if(num>maxCrew)
	{
		Trace("Error!!! Overup maximum crew quantity (character=" + _refCharacter.index + ")");
		_refCharacter.Ship.Crew.Quantity = maxCrew;
		return false;
	}
	if (num < 0) num = 0; // boal fix
	_refCharacter.Ship.Crew.Quantity = num;
	return true;
}

void SetCrewQuantityFull(ref _refCharacter)
{
	// LEO: комплектуем заново - лазарет обязан опустеть, иначе актив ставится в максимум ПОВЕРХ раненых и
	// GetFreeCrewQuantity уходит в минус. Ловилось на вечных сторожевиках: раненые у ИИ не лечатся (by
	// design), а месячный RepairDefendersNextDayUpdate доливает команду. Гейт по геттеру обязателен -
	// SetWoundedQuantity завёл бы атрибут лазарета на КАЖДОМ генерируемом корабле.
	if(GetWoundedQuantity(_refCharacter) > 0) SetWoundedQuantity(_refCharacter, 0);
	SetCrewQuantity(_refCharacter, GetMaxCrewQuantity(_refCharacter));
}

int SetCrewQuantityOverMax(ref _refCharacter, int num)
{
	if (num < 0) num = 0; // boal fix
	_refCharacter.Ship.Crew.Quantity = num;
	return true;
}

int AddCharacterCrew(ref _refCharacter,int num)
{
	return SetCrewQuantity(_refCharacter,GetCrewQuantity(_refCharacter)+num);
}

int RemoveCharacterCrew(ref _refCharacter,int num)
{
	int curCrew = GetCrewQuantity(_refCharacter);
	if(curCrew<num)
	{
		SetCrewQuantity(_refCharacter,0);
		return false;
	}
	SetCrewQuantity(_refCharacter,curCrew-num);
	return true;
}

// ===================== LEO: РАНЕНАЯ КОМАНДА (Модель B) =====================
// Раненые хранятся ОТДЕЛЬНЫМ фантом-пулом ship.Crew.wounded ПОВЕРХ активной команды
// ship.Crew.Quantity (её семантику не трогаем). Раненых физически нет в Quantity, поэтому
// они автоматически не влияют на ТТХ/мораль/зарплату/абордаж-силу, не переносятся между
// кораблями и гибнут с кораблём. raw (все тела) = Quantity + wounded — только для баров/меню.
#define WND_P_BASE			0.01	// LEO: базовый шанс "ранят, а не убьют" при навыке Защиты 1
#define WND_P_SKILLSPAN		0.49	// LEO: прирост шанса к навыку 100 (итог диапазон 0.01..0.50)
#define WND_P_DOCPERK		0.10	// LEO: +10% к шансу ранить за КАЖДЫЙ перк врача (3 перка = +30%; навык100+3перка = 0.80)

int GetWoundedQuantity(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Crew.wounded")) return 0;
	if(sti(_refCharacter.Ship.Crew.wounded) < 0) _refCharacter.Ship.Crew.wounded = 0;
	return sti(_refCharacter.Ship.Crew.wounded);
}

// Ставит число раненых. Клампим только по вместимости корабля (страховка).
// ВАЖНО: НЕ клампить по (Max - актив) — в бою актив ещё не уменьшен на момент скима, раненых
// срезало бы в ноль. Инвариант (актив + раненые <= Max) держится сам: раненые набираются ИЗ
// реальных потерь, т.е. актив падает ровно на столько же (new + wounded <= old <= Max).
int SetWoundedQuantity(ref _refCharacter,int num)
{
	if(num < 0) num = 0;
	int maxCrew = GetMaxCrewQuantity(_refCharacter);
	if(num > maxCrew) num = maxCrew;
	_refCharacter.Ship.Crew.wounded = num;
	if(num == 0) ClearWoundedStats(_refCharacter); // лазарет пуст - буфер опыта/морали держать не на ком
	return num;
}

// =================== LEO: БУФЕР РАНЕНЫХ - свои опыт и мораль ===================
// Раненые в жизни активной команды не участвуют (найм/увольнение/перегон/верфь мешают только актив), поэтому
// у них свой пул, замороженный на момент ранения; при выздоровлении вливается обратно по головам.
// Без буфера найм зелёных разбавлял опыт раненых ветеранов НАВСЕГДА: вес считался по GetCrewQuantity (их там
// нет), а результат писался в общий пул. Геттеры дают фолбэк на актив - на старых сейвах буфера ещё нет.

// Актив с защитой от отсутствия атрибута (нестандартные корабли ИИ).
// Ветки явные: динамический доступ .(путь с точками) в Storm ненадёжен, а типов всего три.
float Crew_ExpOrDefault(ref _refCharacter, string sType)
{
	if(sType == "Cannoners")
	{
		if(!CheckAttribute(_refCharacter,"Ship.Crew.Exp.Cannoners")) return 0.0;
		return stf(_refCharacter.Ship.Crew.Exp.Cannoners);
	}
	if(sType == "Soldiers")
	{
		if(!CheckAttribute(_refCharacter,"Ship.Crew.Exp.Soldiers")) return 0.0;
		return stf(_refCharacter.Ship.Crew.Exp.Soldiers);
	}
	if(!CheckAttribute(_refCharacter,"Ship.Crew.Exp.Sailors")) return 0.0;
	return stf(_refCharacter.Ship.Crew.Exp.Sailors);
}

float Crew_MoraleOrDefault(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Crew.morale")) return 50.0; // как в суточном тике: нет морали - считаем нейтральной
	return stf(_refCharacter.Ship.Crew.morale);
}

float GetWoundedExpSailors(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Crew.WndExp.Sailors")) return Crew_ExpOrDefault(_refCharacter, "Sailors");
	return stf(_refCharacter.Ship.Crew.WndExp.Sailors);
}

float GetWoundedExpCannoners(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Crew.WndExp.Cannoners")) return Crew_ExpOrDefault(_refCharacter, "Cannoners");
	return stf(_refCharacter.Ship.Crew.WndExp.Cannoners);
}

float GetWoundedExpSoldiers(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Crew.WndExp.Soldiers")) return Crew_ExpOrDefault(_refCharacter, "Soldiers");
	return stf(_refCharacter.Ship.Crew.WndExp.Soldiers);
}

float GetWoundedMorale(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.Crew.WndMorale")) return Crew_MoraleOrDefault(_refCharacter);
	return stf(_refCharacter.Ship.Crew.WndMorale);
}

void SetWoundedStats(ref _refCharacter,float fSail,float fCann,float fSold,float fMor)
{
	_refCharacter.Ship.Crew.WndExp.Sailors   = fSail;
	_refCharacter.Ship.Crew.WndExp.Cannoners = fCann;
	_refCharacter.Ship.Crew.WndExp.Soldiers  = fSold;
	_refCharacter.Ship.Crew.WndMorale        = fMor;
}

void ClearWoundedStats(ref _refCharacter)
{
	if(CheckAttribute(_refCharacter,"Ship.Crew.WndExp"))   DeleteAttribute(_refCharacter,"Ship.Crew.WndExp");
	if(CheckAttribute(_refCharacter,"Ship.Crew.WndMorale")) DeleteAttribute(_refCharacter,"Ship.Crew.WndMorale");
}

// Влить группу из iAdd человек с указанными характеристиками в буфер раненых, средневзвешенно по головам.
// ВАЖНО: звать ДО AddWounded - вес уже лежащего в лазарете берётся из ТЕКУЩЕГО числа раненых.
void Wounded_MixIn(ref _refCharacter,int iAdd,float fSail,float fCann,float fSold,float fMor)
{
	if(iAdd <= 0) return;
	int iCur = GetWoundedQuantity(_refCharacter);
	if(iCur <= 0)
	{
		SetWoundedStats(_refCharacter, fSail, fCann, fSold, fMor);
		return;
	}
	float fc = makefloat(iCur);
	float fa = makefloat(iAdd);
	float fTotal = fc + fa;
	float nSail = (GetWoundedExpSailors(_refCharacter)   * fc + fSail * fa) / fTotal;
	float nCann = (GetWoundedExpCannoners(_refCharacter) * fc + fCann * fa) / fTotal;
	float nSold = (GetWoundedExpSoldiers(_refCharacter)  * fc + fSold * fa) / fTotal;
	float nMor  = (GetWoundedMorale(_refCharacter)       * fc + fMor  * fa) / fTotal;
	SetWoundedStats(_refCharacter, nSail, nCann, nSold, nMor);
}

// Вернуть iHeal раненых в строй: буфер вливается в АКТИВНЫЙ пул средневзвешенно по головам.
// ВАЖНО: звать ДО RemoveWounded/AddCharacterCrew - вес актива берётся из текущего состава.
void Wounded_MergeToCrew(ref _refCharacter,int iHeal)
{
	if(iHeal <= 0) return;
	int iAct = GetCrewQuantity(_refCharacter);
	float fa = makefloat(iAct);
	float fh = makefloat(iHeal);
	float fTotal = fa + fh;
	if(fTotal <= 0.0) return;
	float nSail = (Crew_ExpOrDefault(_refCharacter,"Sailors")   * fa + GetWoundedExpSailors(_refCharacter)   * fh) / fTotal;
	float nCann = (Crew_ExpOrDefault(_refCharacter,"Cannoners") * fa + GetWoundedExpCannoners(_refCharacter) * fh) / fTotal;
	float nSold = (Crew_ExpOrDefault(_refCharacter,"Soldiers")  * fa + GetWoundedExpSoldiers(_refCharacter)  * fh) / fTotal;
	float nMor  = (Crew_MoraleOrDefault(_refCharacter)          * fa + GetWoundedMorale(_refCharacter)       * fh) / fTotal;
	_refCharacter.Ship.Crew.Exp.Sailors   = nSail;
	_refCharacter.Ship.Crew.Exp.Cannoners = nCann;
	_refCharacter.Ship.Crew.Exp.Soldiers  = nSold;
	_refCharacter.Ship.Crew.morale        = nMor;
}
// =================== LEO: конец блока буфера раненых ===================

int AddWounded(ref _refCharacter,int num)
{
	if(num <= 0) return GetWoundedQuantity(_refCharacter);
	return SetWoundedQuantity(_refCharacter, GetWoundedQuantity(_refCharacter) + num);
}

int RemoveWounded(ref _refCharacter,int num)
{
	if(num <= 0) return GetWoundedQuantity(_refCharacter);
	int cur = GetWoundedQuantity(_refCharacter);
	if(num > cur) num = cur;
	_refCharacter.Ship.Crew.wounded = cur - num;
	if(cur - num == 0) ClearWoundedStats(_refCharacter); // LEO: иначе буфер прилипнет к следующей партии
	return cur - num;
}

// Единая формула конверсии "убит -> ранен" по навыку Защиты владельца корабля.
// killed = сколько матросов реально выбыло из активной команды в этом событии.
// Каждого выбывшего с шансом P спасаем в раненые (кладём в отдельный пул wounded).
// P = 1% при навыке Защиты 1 ... 50% при навыке 100 (линейно) + 10% за каждый перк врача (макс +30%; навык100+3перка = 80%).
// rand() (НЕ dRand): dRand фиксирован на сутки -> в пер-матросном цикле дал бы всем один
// исход; боевые потери идут пачками много раз за день, сейв-скам в морском бою невозможен.
// Возвращает число раненых (уже добавлены в пул через AddWounded).
int Crew_SkimWounded(ref _refCharacter,int killed)
{
	if(killed <= 0) return 0;
	if(CheckAttribute(_refCharacter, "Fort")) return 0; // LEO: форты не копят раненых (не лечатся/не рисуются/не сбрасываются - были бы мёртвые данные)
	int defSkill = GetSummonSkillFromName(_refCharacter, SKILL_DEFENCE); // 1..100
	if(defSkill < 1)   defSkill = 1;
	if(defSkill > 100) defSkill = 100;
	float p = WND_P_BASE + makefloat(defSkill - 1) / 99.0 * WND_P_SKILLSPAN;
	// LEO: каждый перк врача добавляет +10% к шансу ранить (а не убить). Прогрессия Doctor1->Doctor2->EmergentSurgeon: 3 перка = +30%.
	int docPerks = 0;
	if(CheckOfficersPerk(_refCharacter, "Doctor1")) docPerks = docPerks + 1;
	if(CheckOfficersPerk(_refCharacter, "Doctor2")) docPerks = docPerks + 1;
	if(CheckOfficersPerk(_refCharacter, "EmergentSurgeon")) docPerks = docPerks + 1;
	p = p + makefloat(docPerks) * WND_P_DOCPERK;
	if(p > 1.0) p = 1.0;
	int pMille = makeint(p * 1000.0);
	int wounded = 0;
	for(int i = 0; i < killed; i++)
	{
		if(rand(1000) < pMille) wounded++;
	}
	if(wounded > 0)
	{
		// LEO: раненые уносят характеристики команды НА МОМЕНТ РАНЕНИЯ. MixIn строго ДО AddWounded -
		// вес прежних раненых берётся из текущего числа. Читаем через *OrDefault: конверсия крутится
		// на ЛЮБОМ корабле ИИ, у нестандартных пул может быть не заведён.
		Wounded_MixIn(_refCharacter, wounded, Crew_ExpOrDefault(_refCharacter, "Sailors"),
			Crew_ExpOrDefault(_refCharacter, "Cannoners"), Crew_ExpOrDefault(_refCharacter, "Soldiers"),
			Crew_MoraleOrDefault(_refCharacter));
		AddWounded(_refCharacter, wounded);
	}
	return wounded;
}
// =================== LEO: конец блока раненой команды ===================

float GetSailPercent(ref _refCharacter)
{
	if( !CheckAttribute(_refCharacter,"Ship.SP") ) return 100.0;
	float fSP = GetCharacterShipSP(_refCharacter);
	if(fSP<=0.0) return 100.0;
	float fpsp = 100.0*stf(_refCharacter.Ship.SP)/fSP;
	return fpsp;
}
float GetMastPercent(ref _refCharacter)
{
	int nShipType = GetCharacterShipType(_refCharacter);
	ref refBaseShip = GetRealShip(nShipType);
	if (checkattribute(refBaseShip, "mastHP"))
	{
		string sMastNum;
		float fBaddestMast=0.0;//ищем самую поврежденную мачту
		float fMast;
		aref arMasts;
		makearef(arMasts, refBaseShip.mastHP);
		for(int iM=0; iM<GetAttributesNum(arMasts); iM++)
		{
			sMastNum = GetAttributeName(GetAttributeN(arMasts, iM));
			fMast = GetAttributeValue(GetAttributeN(arMasts, iM));
			if (checkattribute(refBaseShip, "mastHPRep."+sMastNum)) fMast -= makefloat(refBaseShip.mastHPRep.(sMastNum));//учитываем отложенный ремонт
			if (fMast>fBaddestMast && fMast<1.0) fBaddestMast = fMast; //полностью сломанные мачты игнорим
		}
		return (1.0-fBaddestMast)*100.0;
	}
	else return 100.0;
}
float GetHullPercent(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Ship.HP")) return 100.0;
	int iHP = GetCharacterShipHP(_refCharacter);
	if(iHP<=0) return 100.0;
	float fphp = 100.0*stf(_refCharacter.Ship.HP)/iHP;
	return fphp;
}

float GetHullPercentWithModifier(ref _refCharacter, int iModifier)
{
	if(!CheckAttribute(_refCharacter,"Ship.HP")) return 100.0;
	int iHP = GetCharacterShipHP(_refCharacter);
	if(iHP<=0) return 100.0;
	float fphp = 100.0*(stf(_refCharacter.Ship.HP) + iModifier)/iHP;
	return fphp;
}

float GetSailRPD(ref _refCharacter) // процент ремонта парусов в день
{
	float repairSkill = GetSummonSkillFromNameToOld(_refCharacter, SKILL_REPAIR);
	if(CheckOfficersPerk(_refCharacter, "Carpenter"))
	{
		repairSkill = repairSkill + 1;//+10 навыка ремонт
	}
	if(IsEquipCharacterByArtefact(_refCharacter, "talisman7")) repairSkill = repairSkill * 1.5;
	float damagePercent = 100.0 - GetSailPercent(_refCharacter);
	if (damagePercent == 0.0) return 0.0;

	float ret = repairSkill*25.0 / (damagePercent+15) + 2;
	if (S_armor(_refCharacter)) ret /= 3; // СФ
	if (ret > damagePercent) ret = damagePercent;
	return ret;  //boal
}
float GetHullRPD(ref _refCharacter) // процент ремонта корпуса в день
{
	float repairSkill = GetSummonSkillFromNameToOld(_refCharacter, SKILL_REPAIR);
	if(CheckOfficersPerk(_refCharacter, "Carpenter"))
	{
		repairSkill = repairSkill + 1;//+10 навыка ремонт
	}
	if(IsEquipCharacterByArtefact(_refCharacter, "talisman7")) repairSkill = repairSkill * 1.5;
	float damagePercent = 100.0 - GetHullPercent(_refCharacter);

	float ret = (repairSkill+2)/36 * damagePercent;
	if (S_armor(_refCharacter)) ret /= 3; // СФ
	if (ret > damagePercent) ret = damagePercent;
	return ret;  //boal
}
float GetSailSPP(ref _refCharacter) // количество парусины на один процент починки
{
	float ret = 8-GetCharacterShipClass(_refCharacter);

	if (CheckOfficersPerk(_refCharacter, "Builder"))
	{
		ret = ret * 0.9; // потребность ниже
	}
	if (S_armor(_refCharacter)) ret *= 3;

	return ret;
}
float GetHullPPP(ref _refCharacter) // количество досок на один процент починки
{
	float ret = 8-GetCharacterShipClass(_refCharacter);

	float HPpercent = GetCharacterShipHP(_refCharacter) / 700.0;

	if (HPpercent > ret) ret = HPpercent;

	if (CheckOfficersPerk(_refCharacter, "Builder"))
	{
		ret = ret * 0.9; // потребность ниже
	}
	if (S_armor(_refCharacter)) ret *= 3; // СФ

	return ret;
}
// расчет починки корпуса
float GetHullRepairDay(ref _refCharacter, bool _qty) // процент ремонта корпуса в день с материалом
{
    float repPercent = 0.0;
    float matQ, tmpf;

    matQ = 0;
	if (GetHullPercent(_refCharacter)<100.0 )
	{
		repPercent = GetHullRPD(_refCharacter);
		matQ = repPercent*GetHullPPP(_refCharacter);
		tmpf = GetRepairGoods(true,_refCharacter);
		if (tmpf >= 0)
		{
			if (tmpf < matQ)
			{
                matQ = tmpf;
				repPercent = tmpf/GetHullPPP(_refCharacter);
			}
        }
	}
	if (_qty)
	{
	    return matQ;
	}
	return repPercent;
}

float GetSailRepairDay(ref _refCharacter, bool _qty) // расчет починки парусов
{
    float repPercent = 0.0;
    float matQ, tmpf;

    matQ = 0;

	if (GetSailPercent(_refCharacter)<100.0 )
	{
		repPercent = GetSailRPD(_refCharacter);
		matQ = repPercent*GetSailSPP(_refCharacter);
		tmpf = GetRepairGoods(false,_refCharacter);
		if (tmpf >= 0)
		{
			if (tmpf < matQ)
			{
                matQ = tmpf;
				repPercent = tmpf/GetSailSPP(_refCharacter);
			}
        }
	}
	if (_qty)
	{
	    return matQ;
	}
	return repPercent;
}
// Fellowtravels utilites
// работа с пассажирами
int GetPassengersQuantity(ref _refCharacter)
{
	if(!CheckAttribute(_refCharacter,"Fellows.Passengers.Quantity")) return 0;
	return sti(_refCharacter.Fellows.Passengers.Quantity);
}

// пассажиры без пленных и квестовых boal
int GetOfficerPassengerQuantity(ref _refCharacter)
{
	int psgQuant = GetPassengersQuantity(_refCharacter);
	int curIdx=0;
	ref curChar;
	int cn;
	int how = 0;
	bool ok;

	for (int i=0; i<psgQuant; i++)
	{
		cn = GetPassenger(_refCharacter,i);
		if(cn==-1) break;

		curChar = GetCharacter(cn);
		ok = CheckAttribute(curChar, "prisoned") && curChar.prisoned == true;
		if (!ok && GetRemovable(curChar))
		{
   			how++;
		}
	}

	return how;
}

int GetNotCaptivePassengersQuantity(ref _refCharacter)
{
	int result, idx;
	result = 0;
	idx = 0;
	if(!CheckAttribute(_refCharacter,"Fellows.Passengers.Quantity")) return 0;
	for (int i=0; i <sti(_refCharacter.Fellows.Passengers.Quantity); i++)
	{
		bool bIsPrisoned = CheckAttribute(characters[idx],"prisoned");
		if(!bIsPrisoned)
		{
			result = result+1;
		}
	}
	return result;
}

int GetFreePassengersQuantity(ref _refCharacter)
{
	int result, idx;
	result = 0;
	idx = 0;
	if(!CheckAttribute(_refCharacter,"Fellows.Passengers.Quantity")) return 0;
	for (int i=0; i <sti(_refCharacter.Fellows.Passengers.Quantity); i++)
	{
		idx = GetPassenger( _refCharacter,i);
		if(!CheckAttribute(&characters[idx], "isfree"))
		{
			result = result+1;
		}
	}
	return result;
}

int GetNotQuestPassengersQuantity(ref _refCharacter)
{
	int result, idx;
	bool bOk;

	result = 0;
	idx = 0;
	if(!CheckAttribute(_refCharacter,"Fellows.Passengers.Quantity")) return 0;
	for (int i=0; i <sti(_refCharacter.Fellows.Passengers.Quantity); i++)
	{
		idx = GetPassenger( _refCharacter,i);

		bOk =  CheckAttribute(&characters[idx], "prisoned") && sti(characters[idx].prisoned) == true;
		if (!bOk && !CheckAttribute(&characters[idx], "isquest") && !CheckAttribute(&characters[idx],"nonremovable"))
		{
			result = result+1;
		}
	}
	return result;
}

int GetNotQuestFreePassengersQuantity(ref _refCharacter)
{
	int result, idx;
	result = 0;
	idx = 0;
	bool ok;
	if(!CheckAttribute(_refCharacter,"Fellows.Passengers.Quantity")) return 0;
	for (int i=0; i <sti(_refCharacter.Fellows.Passengers.Quantity); i++)
	{
		idx = GetPassenger( _refCharacter,i);
		if (idx >0)
		{
			ok = !CheckAttribute(&characters[idx], "prisoned") || sti(characters[idx].prisoned) != true;
			if (ok && !CheckAttribute(&characters[idx], "isquest") && !CheckAttribute(&characters[idx], "isfree"))   //to_do  isquest?
			{
				result = result+1;
			}
		}
	}
	return result;
}

int GetPassenger(ref _refCharacter,int idx)
{
	if(idx<0) return -1;
	if(idx>=GetPassengersQuantity(_refCharacter)) return -1;

	string PsgAttrName = "id"+(idx+1);
	if(!CheckAttribute(_refCharacter,"Fellows.Passengers."+PsgAttrName)) return -1;
	return sti(_refCharacter.Fellows.Passengers.(PsgAttrName));
}

int GetPassengerEx(ref _refCharacter,int idx)
{
	if(idx < 0)
	{
		return -1;
	}
	if(idx > GetPassengersQuantity(_refCharacter))
	{
		return -1;
	}
	if(idx == 0)
	{
		return nMainCharacterIndex;
	}
	string PsgAttrName = "id" + (idx);
	if(!CheckAttribute(_refCharacter,"Fellows.Passengers."+PsgAttrName))
	{
		return -1;
	}
	return sti(_refCharacter.Fellows.Passengers.(PsgAttrName));
}

int GetPassengerNumber(ref _refCharacter,int findCharacterIdx)
{
	int psgQuant = GetPassengersQuantity(_refCharacter);
	int cn;
	ref cr;
	for(int i=0; i<psgQuant; i++)
	{
		cn = GetPassenger(_refCharacter,i);
		if(cn==-1) break;
		cr = GetCharacter(cn);
		if(findCharacterIdx==sti(cr.index)) return i;
	}
	return -1;
}
int GetNotCaptivePassenger(ref _refCharacter,int idx)
{
	if(idx<0) return -1;
	int psgQuant = GetPassengersQuantity(_refCharacter);

	int curIdx=0;
	ref curChar;
	int cn;
	for(int i=0;i<psgQuant;i++)
	{
		cn = GetPassenger(_refCharacter,i);
		if(cn==-1) break;

		curChar = GetCharacter(cn);
		if(CheckAttribute(curChar,"prisoned"))
		{
			if(sti(curChar.prisoned)==true) continue;
		}
		if(curIdx==idx)	return sti(curChar.index);
		curIdx++;
	}
	return -1;
}

int GetFreePassenger(ref _refCharacter,int idx)
{
	if(idx<0) return -1;
	int psgQuant = GetPassengersQuantity(_refCharacter);

	int curIdx=0;
	ref curChar;
	int cn;
	for(int i=0;i<psgQuant;i++)
	{
		cn = GetPassenger(_refCharacter,i);
		if(cn==-1) break;

		curChar = GetCharacter(cn);
		if(CheckAttribute(curChar,"isfree"))
		{
			continue;
		}
		if(curIdx==idx)	return sti(curChar.index);
		curIdx++;
	}
	return -1;
}

int GetNotQuestPassenger(ref _refCharacter,int idx)
{
	if(idx<0) return -1;
	int psgQuant = GetPassengersQuantity(_refCharacter);

	int curIdx=0;
	ref curChar;
	int cn;
	for(int i=0;i<psgQuant;i++)
	{
		cn = GetPassenger(_refCharacter,i);
		if(cn==-1) break;

		curChar = GetCharacter(cn);
		if(CheckAttribute(curChar,"isquest") || CheckAttribute(curChar,"isfree"))
		{
			continue;
		}
		if(curIdx==idx)	return sti(curChar.index);
		curIdx++;
	}
	return -1;
}

int ChangePassenger(ref _refCharacter,int idx, int psngIdx)
{
	int retVal = GetPassenger(_refCharacter,idx);
	if(idx>=0)
	{
		string PsgAttrName = "id"+(idx+1);
		_refCharacter.Fellows.Passengers.(PsgAttrName) = psngIdx;
	}
	return retVal;
}
int AddPassenger(ref _refCharacter,ref _refPassenger, int prisonFlag)
{
	ref characterRef;
	int PsgQuantity = GetPassengersQuantity(_refCharacter);
	if(PsgQuantity<PASSENGERS_MAX)
	{
		aref tmpRef; makearef(tmpRef,_refCharacter.Fellows.Passengers);
		string PsgAttrName;
		for(int i=0;i<PsgQuantity;i++)
		{
			PsgAttrName = "id"+(i+1);
			characterRef = GetCharacter(sti(tmpRef.(PsgAttrName)));
			if(tmpRef.(PsgAttrName) == _refPassenger.index && sti(characterRef.id) == 0) return PsgQuantity;
		}
		PsgQuantity++;
		tmpRef.Quantity = PsgQuantity;
		PsgAttrName = "id"+PsgQuantity;
		tmpRef.(PsgAttrName) = _refPassenger.index;
		if(prisonFlag==true)	_refPassenger.prisoned = true;
	}
	else	trace("Overup maximum passengers quantity");
	return PsgQuantity;
}
int RemovePassenger(ref _refCharacter,ref _refPassenger)
{
 	if (sti(_refCharacter.index) == GetMainCharacterIndex())
	{
		CheckForReleaseOfficer(sti(_refPassenger.index));  // boal super fix
	}
	else
	{
	    RemoveOfficersIndex(_refCharacter,sti(_refPassenger.index));
	}
	int PsgQuantity = GetPassengersQuantity(_refCharacter);
	int psgNum = GetPassengerNumber(_refCharacter,sti(_refPassenger.index));
	if(psgNum==-1) return PsgQuantity;

	aref tmpRef;
	makearef(tmpRef,_refCharacter.Fellows.Passengers);
	string inPsgAttrName,outPsgAttrName;
	for(int i=(psgNum+1); i<PsgQuantity; i++)
	{
		inPsgAttrName = "id"+i;
		outPsgAttrName = "id"+(i+1);
		tmpRef.(inPsgAttrName) = tmpRef.(outPsgAttrName);
	}

	outPsgAttrName = "id"+PsgQuantity;
	DeleteAttribute(tmpRef,outPsgAttrName);
	PsgQuantity--;
	tmpRef.Quantity = PsgQuantity;
	return PsgQuantity;
}

int FindFellowtravellers(ref _refCharacter,ref _refFindCharacter)
{
	int i;
	string stmp;
	aref atmp;
	aref curref;

	if(sti(_refFindCharacter.index)==-1) return FELLOWTRAVEL_NO;
	if(CheckAttribute(_refFindCharacter,"prisoned"))
	{
		if(sti(_refFindCharacter.prisoned)==true) return FELLOWTRAVEL_CAPTIVE;
	}
	for(i=1;i<=MAX_NUM_FIGHTERS;i++)
	{
		if( sti(_refFindCharacter.index) == GetOfficersIndex(_refCharacter,i) )	return FELLOWTRAVEL_OFFICER;
	}
	for(i=0;i<GetPassengersQuantity(_refCharacter);i++)
	{
		if(sti(_refFindCharacter.index)==GetPassenger(_refCharacter,i))	return FELLOWTRAVEL_PASSENGER;
	}
	for(i=1;i<COMPANION_MAX;i++)
	{
		if( GetCompanionIndex(_refCharacter,i)==sti(_refFindCharacter.index) )
		{
			return FELLOWTRAVEL_COMPANION;
		}
	}
	return FELLOWTRAVEL_NO;
}

// ==> eddy
bool CheckPassengerInCharacter(ref _refBaseChar, string _seekId)
{
	int psgQuant = GetPassengersQuantity(_refBaseChar);
    if(psgQuant<0) return false;
	int cn;
	for(int i=0;i<psgQuant;i++)
	{
		cn = GetPassenger(_refBaseChar,i);
		if(cn==-1) continue;
		if (characters[cn].id == _seekId) return true;
	}
	return false;
}

// работа с компаньонами
int SetCompanionIndex(ref _refCharacter,int _CompanionNum, int _CompanionIdx)
{
  if(_CompanionNum == -1)
	{
		for(int i = 1; i < COMPANION_MAX; i++)
		{
			if (GetCompanionIndex(_refCharacter, i) == -1)
			{
				_CompanionNum = i;
				break;
			}
		}
	}
	if(_CompanionNum < 1) return -1;
	if(_CompanionNum > COMPANION_MAX - 1) return -1;

	if(_CompanionIdx!=-1)
	{
		for(i=0;i<COMPANION_MAX;i++)
		{
			if(GetCompanionIndex(_refCharacter,i)==_CompanionIdx) return -1;
		}
	}

	string compName = "id"+_CompanionNum;
	int retVal = GetCompanionIndex(_refCharacter,_CompanionNum);
	_refCharacter.Fellows.Companions.(compName) = _CompanionIdx;

	if( _CompanionIdx>=0 && CheckAttribute(&Characters[_CompanionIdx],"nation") ) {
		Characters[_CompanionIdx].prev_nation = Characters[_CompanionIdx].nation;
		Characters[_CompanionIdx].nation = _refCharacter.nation;
		Characters[_CompanionIdx].location = "none";//fix
	}
	if( retVal>=0 && CheckAttribute(&Characters[retVal],"prev_nation") ) {
		Characters[retVal].nation = Characters[retVal].prev_nation;
		Characters[retVal].location = "none"; //fix
	}

	Event(EVENT_CHANGE_COMPANIONS,"");
	return _CompanionIdx;
}
// работа с компаньонами
int CheckCompanionIndex(ref _refCharacter,int _CompanionNum, int _CompanionIdx)
{
  if(_CompanionNum == -1)
	{
		for(int i = 1; i < COMPANION_MAX; i++)
		{
			if (GetCompanionIndex(_refCharacter, i) == -1)
			{
				_CompanionNum = i;
				break;
			}
		}
	}
	if(_CompanionNum < 1) return -1;
	if(_CompanionNum > COMPANION_MAX - 1) return -1;

	if(_CompanionIdx!=-1)
	{
		for(i=0;i<COMPANION_MAX;i++)
		{
			if(GetCompanionIndex(_refCharacter,i)==_CompanionIdx) return -1;
		}
	}
	return _CompanionIdx;
}
int RemoveCharacterCompanion(ref _refCharacter, ref refCompanion)
{
	string compName;
	int i;

	aref refComps;
	makearef(refComps,_refCharacter.Fellows.Companions);
	for(i=1; i<COMPANION_MAX; i++)  // был баг к3
	{
		compName = "id"+i;
		if(CheckAttribute(refComps,compName) && refComps.(compName)==refCompanion.index)
		{
			refComps.(compName) = -1;
			refCompanion.location = "none";
			refCompanion.location.group = _refCharacter.location.group;
			refCompanion.location.locator = _refCharacter.location.locator;
			Event(EVENT_CHANGE_COMPANIONS,"");
			DeleteSpacesInCompanions();
			return i;
		}
	}
	return -1;
}

void DeleteSpacesInCompanions() // закрываем "дырки" в интерфейсе при удалении компаньона
{	
	int shiftCounter = 0;
	for(int i = 1; i < COMPANION_MAX; i++) // заменяем слоты по порядку
	{
		string sCompID = "id"+i;
		int iOffID = pchar.Fellows.Companions.(sCompID);
		if (iOffID == -1) {
			shiftCounter++;
			continue;
		}

		sCompID = "id"+(i - shiftCounter);
		pchar.Fellows.Companions.(sCompID) = iOffID;
	}

	for(i = COMPANION_MAX - shiftCounter; i < COMPANION_MAX; i++) //дублирующие слоты освобождаем
	{
		sCompID = "id"+i;
		pchar.Fellows.Companions.(sCompID) = -1;
	}
}

int GetCompanionIndex(ref _refCharacter,int _CompanionNum)
{
	if(_CompanionNum < 0)
	{
		return -1;
	}
	if(_CompanionNum > (COMPANION_MAX - 1))
	{
		return -1;
	}
	if(_CompanionNum==0)
	{
		if (!CheckAttribute(_refCharacter,"index"))
		{
			return -1;
		}
		return sti(_refCharacter.index);
	}

	string compName = "id"+_CompanionNum;
	if(!CheckAttribute(_refCharacter, "Fellows.Companions."+compName))
	{
		return -1;
	}
	if(sti(_refCharacter.Fellows.Companions.(compName)) < 1)
	{
		return -1;
	}
	if(sti(characters[sti(_refCharacter.Fellows.Companions.(compName))].ship.type) != SHIP_NOTUSED)
	{
		return sti(_refCharacter.Fellows.Companions.(compName));
	}
	return -1;
}
int GetCompanionNumber(ref _refCharacter,int _CompanionIdx)
{
	for(int i=0; i<COMPANION_MAX; i++)
	{
		if( GetCompanionIndex(_refCharacter,i) == _CompanionIdx ) return i;
	}
	return -1;
}
int GetCompanionQuantity(ref _refCharacter)
{
	int qn = 0;
	for(int i=0; i<COMPANION_MAX; i++)
	{
		if( GetCompanionIndex(_refCharacter,i)>=0 ) qn++;
	}
	if(qn >= COMPANION_MAX) UnlockAchievement("ships", 3);
	return qn;
}
// компаньоны без квестовых (NonRemovable, метка "Кв." в интерфейсе) - для подсчёта занятых офицерских мест
int GetNotQuestCompanionQuantity(ref _refCharacter)
{
	int qn = 0;
	int cn;
	for(int i=0; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if(cn < 0) continue;
		if(!GetRemovable(&characters[cn])) continue;
		qn++;
	}
	return qn;
}
// нигде не юзается
int GetRemovableCompanionsNumber(ref _refCharacter)
{
	int qn = 0;
	int cn = 1;
	for(int i=0; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if(cn > 0 && GetShipRemovable(&characters[cn]) == true)
		{
			qn++;
		}
	}
	return qn;
}

// ==> eddy
bool CheckCompanionInCharacter(ref _refBaseChar, string _seekId)
{
	int cn;
	for(int i=0;i<COMPANION_MAX;i++)
	{
		cn = GetCompanionIndex(_refBaseChar,i);
		if(cn==-1) continue;
		if (characters[cn].id == _seekId) return true;
	}
	return false;
}

// работа с офицерами
int GetOfficersQuantity(ref _refCharacter)
{
	int idx=0;
	for(int i=1; i<=MAX_NUM_FIGHTERS; i++)
	{
		if( GetOfficersIndex(_refCharacter,i)!=-1 ) idx++;
	}
	return idx;
}
int GetOfficersIndex(ref _refCharacter,int _OfficerNum)
{
	if(_OfficerNum<0) return -1;
	if(_OfficerNum>MAX_NUM_FIGHTERS) return -1;
	if(_OfficerNum==0)
    {
        if(!CheckAttribute(_refCharacter,"index")) return -1; // boal fix
        return MakeInt(_refCharacter.index);
    }

	string compName = "id"+_OfficerNum;
	if(!CheckAttribute(_refCharacter,"Fellows.Passengers.Officers."+compName)) return -1;
	if(sti(_refCharacter.Fellows.Passengers.Officers.(compName)) < 1)
	{
		return - 1;
	}
	return sti(_refCharacter.Fellows.Passengers.Officers.(compName));
}

int bAscoldForceRestore = 0; // LEO: 1 = форс-восстановление абордажников по Аскольду (минует гард раненых - обмен тел не должен терять команду)
int SetOfficersIndex(ref _refCharacter,int _OfficerNum, int _OfficerIdx)
{
	int i;
	// раненого (контузия) на должность абордажника не ставим - ждём выздоровления
	if(_OfficerIdx >= 0 && bAscoldForceRestore == 0 && CheckAttribute(&Characters[_OfficerIdx], "HPminusDaysNeedtoRestore")) return -1;
    if(_OfficerNum == -1)
	{
		for(i=1; i<=MAX_NUM_FIGHTERS; i++)
		{
			if(GetOfficersIndex(_refCharacter, i) == -1)
			{
				_OfficerNum = i;
				break;
			}
		}
        // fix
        if (_OfficerNum == -1)
        {
            _OfficerNum = MAX_NUM_FIGHTERS; // нет места?? да пофиг
        }
	}
	if(_OfficerNum<1) return _OfficerIdx;
	if(_OfficerNum>MAX_NUM_FIGHTERS) return _OfficerIdx;

	if(_OfficerIdx!=-1)
	{
		for(i=1;i<=MAX_NUM_FIGHTERS;i++)
		{
			if(GetOfficersIndex(_refCharacter,i)==_OfficerIdx) return -1;
		}
		AddPassenger(_refCharacter,GetCharacter(_OfficerIdx),false);
	}

	string compName = "id"+_OfficerNum;
	int retVal = GetOfficersIndex(_refCharacter,_OfficerNum);
	_refCharacter.Fellows.Passengers.Officers.(compName) = _OfficerIdx;
	if(_OfficerIdx>=0)
	{
		LAi_SetOfficerType(GetCharacter(_OfficerIdx));
		Characters[_OfficerIdx].location = _refCharacter.location;
	}
	if(retVal>=0)
	{
		LAi_SetCitizenTypeNoGroup(GetCharacter(retVal));
		Characters[retVal].location = "none";
	}
	Event(EVENT_CHANGE_OFFICERS,"");
	if (_OfficerIdx != -1)
	{
		SendMessage(Characters[_OfficerIdx], "l", MSG_CHARACTER_SET_OFFICER_FLAG);
		/* "Онлайн" обновление показа таргета */
		if(sti(InterfaceStates.CharCapTargetOfficers))
		{
			SendMessage(Characters[_OfficerIdx], "l", MSG_CHARACTER_SHOW_TARGET);
		}
		else
		{
			SendMessage(Characters[_OfficerIdx], "l", MSG_CHARACTER_HIDE_TARGET);
		}
	}

	return retVal;
}
bool RemoveOfficersIndex(ref _refCharacter, int _OfficerIdx)
{
	if(_OfficerIdx==-1) return false;
	for(int i=1; i<=MAX_NUM_FIGHTERS; i++)
	{
		if(GetOfficersIndex(_refCharacter,i) == _OfficerIdx)
		{
			SetOfficersIndex(_refCharacter,i,-1);
			SendMessage(Characters[_OfficerIdx], "l", MSG_CHARACTER_CLEAR_OFFICER_FLAG);
			return true;
		}
	}
	return false;
}

/* Отключить показ лога денег ГГ для однократного вызова AddMoneyToCharacter. После вызова флаг сброситься на true */
void setShowMoneyLogValue(bool showLog)
{
	showMoneyLog_default = showLog;
}

/* Вернуть флаг показа лога денег ГГ для однократного вызова AddMoneyToCharacter */
bool getShowMoneyLogValue()
{
	return showMoneyLog_default;
}

int AddMoneyToCharacter(ref _refCharacter,int _Money)
{
	// boal -->
	if (_Money < 0 && sti(_refCharacter.Money) < abs(_Money))
	{
	    _Money = -sti(_refCharacter.Money);
	}
	// boal <--
	int newMoney = sti(_refCharacter.Money) + _Money;
	if(newMoney<0) newMoney=0;
	_refCharacter.Money = newMoney;

    //boal -->
	if (sti(_refCharacter.index) == GetMainCharacterIndex()) // флаг лога
	{
		if (_Money > 0)
		{
      if(getShowMoneyLogValue())
				{
			    Log_SetStringToLogColorAnim(argb(0, 90, 220, 90), "+" + MoneySpaced(_Money) + "\1" + GetConvertStrWithReplace("Variable_CharacterUtilite_2", "Logs.txt", "#space#", " ")); // LEO: приход денег — зелёным, обычный "+", с анимацией; "\1" = маркер "не красить" -> слово "золотых" остаётся белым (цветится только сумма)
			    PlaySound("interface\uplata.wav"); // LEO: звук операции с деньгами (получение)
        }
			Statistic_AddValue(Pchar, "Money_get", _Money);
		}
		else
		{
		    if (_Money < 0)
			{
         if(getShowMoneyLogValue())
				{
				  Log_SetStringToLogColorAnim(argb(0, 230, 90, 90), "-" + MoneySpaced(abs(_Money)) + "\1" + GetConvertStrWithReplace("Variable_CharacterUtilite_4", "Logs.txt", "#space#", " ")); // LEO: расход денег — красным, обычный "-", с анимацией; "\1" = маркер "не красить" -> слово "золотых" остаётся белым (цветится только сумма)
				  PlaySound("interface\uplata.wav"); // LEO: звук операции с деньгами (трата)
        }
        
				Statistic_AddValue(Pchar, "Money_spend", abs(_Money));
			}
		}
		// Открываем достижение
		CheckAndUnlock("money", sti(_refCharacter.Money));
	}
	/* Восстанавливаем показ лога, который был отключен при вызове азартной игры. Обязательно вызывать */
	setShowMoneyLogValue(true);
	// boal <--
	return newMoney;
}

// AddAchievementPoints / UnlockAchievement / AchievementsCounter_genquests
// перенесены в Program\Achievements.c (рефакторинг достижений).

void SetBaseShipData(ref refCharacter)
{
    int  i;
    aref refShip;
    int  nShipType;
    ref  refBaseShip;

	if (CheckAttribute(refCharacter,"Ship"))
	{
		if(!CheckAttribute(refCharacter, "ship.upgrades"))
		{
			refCharacter.ship.upgrades.hull = 1;
			refCharacter.ship.upgrades.sails = 1;
			refCharacter.ship.upgrades.cannons = 1;
		}
		makearef(refShip,refCharacter.Ship);
		nShipType = GetCharacterShipType(refCharacter);
		if(nShipType==SHIP_NOTUSED) return;

		refBaseShip = GetRealShip(nShipType);

		if(!CheckAttribute(refBaseShip, "HP"))
		{
			trace ("ship have not HP.");
			return;
		}

		refShip.HP = refBaseShip.HP;
		refShip.SP = refBaseShip.SP;

		if (!CheckAttribute(refShip,"soiling"))
		{
			refShip.soiling = 0;
		}

		refShip.Pos.x = 0;
		refShip.Pos.y = 0;
		refShip.Pos.z = 0;
		refShip.Ang = "";

		if (!CheckAttribute(refCharacter,"DontRefresh"))
		{
			refShip.Cannons.Charge.Type = GOOD_BALLS;

			if (!CheckAttribute(refShip,"Cannons.Type"))
			{
				refShip.Cannons.Type = GetCannonByTypeAndCaliber("cannon", sti(refBaseShip.MaxCaliber)); // MakeInt(refBaseShip.Cannon);
			}

			if (!CheckAttribute(refShip,"Crew.Morale"))
			{
				if (!HasSubStr(refCharacter.id, "FortDefender"))
					refShip.Crew.Morale = 20 + rand(79);
				else
					refShip.Crew.Morale = 100;
			}
			if (!CheckAttribute(refShip,"Crew.Quantity"))
			{
				refShip.Crew.Quantity = refBaseShip.OptCrew; // оптимальная команда
			}

			SetGoodsInitNull(refCharacter); // boal пееренс в метод
			// новый опыт
			if(!CheckAttribute(refCharacter, "ship.crew.Exp"))
			{
				if (!HasSubStr(refCharacter.id, "FortDefender"))
				{
					refCharacter.Ship.Crew.Exp.Sailors   = 1 + rand(80);
					refCharacter.Ship.Crew.Exp.Cannoners = 1 + rand(80);
					refCharacter.Ship.Crew.Exp.Soldiers  = 1 + rand(80);
				}
				else
				{
					refCharacter.Ship.Crew.Exp.Sailors   = 100;
					refCharacter.Ship.Crew.Exp.Cannoners = 100;
					refCharacter.Ship.Crew.Exp.Soldiers  = 100;
				}
			}
			int iGoodN = 0;
			int iGoodR = 0;

			// boal -->
			i = GetCharacterFreeSpace(refCharacter,GOOD_POWDER) / 40;
			if(i>0)
			{
				if(i>=500)
				{
					SetCharacterGoods(refCharacter,GOOD_POWDER, 500 - rand(50));
				} else
				{
					SetCharacterGoods(refCharacter,GOOD_POWDER,i);
				}
			}
			// boal <--
			// bombs
			i = GetCharacterFreeSpace(refCharacter,GOOD_BOMBS) / 42;
			if(i>0)
			{
				if(i > 600)
				{
					i = 600;
				}
				iGoodN = 20;
				iGoodR = rand(i - iGoodN);
				if(iGoodR < 0)
				{
					iGoodR = 0;
				}
				iGoodN = iGoodN + iGoodR;
				SetCharacterGoods(refCharacter,GOOD_BOMBS,iGoodN);
			}

			// grapes
			i = GetCharacterFreeSpace(refCharacter,GOOD_GRAPES) / 60;
			if(i>0)
			{
				if(i > 200)
				{
					i = 200;
				}
				iGoodN = 20;
				iGoodR = rand(i - iGoodN);
				if(iGoodR < 0)
				{
					iGoodR = 0;
				}
				iGoodN = iGoodN + iGoodR;
				SetCharacterGoods(refCharacter,GOOD_GRAPES,iGoodN);
			}

			// knippels
			i = GetCharacterFreeSpace(refCharacter,GOOD_KNIPPELS) / 60;
			if(i>0)
			{
				if(i > 200)
				{
					i = 200;
				}
				iGoodN = 20;
				iGoodR = rand(i - iGoodN);
				if(iGoodR < 0)
				{
					iGoodR = 0;
				}
				iGoodN = iGoodN + iGoodR;
				SetCharacterGoods(refCharacter,GOOD_KNIPPELS,iGoodN);
			}

			// cannonballs
			i = GetCharacterFreeSpace(refCharacter,GOOD_BALLS) / 42;
			if(i>0)
			{
				if(i > 800)
				{
					i = 800;
				}
				iGoodN = 20;
				iGoodR = rand(i - iGoodN);
				if(iGoodR < 0)
				{
					iGoodR = 0;
				}
				iGoodN = iGoodN + iGoodR;
				SetCharacterGoods(refCharacter,GOOD_BALLS,iGoodN);
			}

			//food
			i = GetCharacterFreeSpace(refCharacter,GOOD_FOOD) / 20;
			if(i>0)
			{
				if(i > 300)
				{
					i = 300;
				}
				iGoodN = 5;
				iGoodR = rand(i - iGoodN);
				if(iGoodR < 0)
				{
					iGoodR = 0;
				}
				iGoodN = iGoodN + iGoodR;
				SetCharacterGoods(refCharacter,GOOD_FOOD,iGoodN);
			}
			//GOOD_WEAPON
			i = GetCharacterFreeSpace(refCharacter,GOOD_WEAPON) / 60;
			if(i>0)
			{
				if(i > 300)
				{
					i = 300;
				}
				iGoodN = 5;
				iGoodR = rand(i - iGoodN);
				if(iGoodR < 0)
				{
					iGoodR = 0;
				}
				iGoodN = iGoodN + iGoodR;
				SetCharacterGoods(refCharacter,GOOD_WEAPON,iGoodN);
			}
			//
			i = GetCharacterFreeSpace(refCharacter,GOOD_MEDICAMENT) / 100;
			if(i>0)
			{
				if(i > 300)
				{
					i = 300;
				}
				iGoodN = 5;
				iGoodR = rand(i - iGoodN);
				if(iGoodR < 0)
				{
					iGoodR = 0;
				}
				iGoodN = iGoodN + iGoodR;
				SetCharacterGoods(refCharacter,GOOD_MEDICAMENT,iGoodN);
			}
		}
	}
	
	if (!CheckAttribute(refCharacter,"DontRefresh"))
	{
		refCharacter.ship.crew.disease = 0;
		SetBermudeTuningShipStates(refCharacter);
		//Mett: nation sails —->
		if(sti(refCharacter.nation) == PIRATE)
		{
			refBaseShip.ship.upgrades.sails = 38 + rand(50); // LEO: пиратские паруса
		}
		else refBaseShip.ship.upgrades.sails = 1 + rand(22); // LEO: все остальные
	}
	if (CheckAttribute(refCharacter,"DontRefresh")) DeleteAttribute(refCharacter,"DontRefresh");
	// <-—

	//Debug —->
	Dev_Trace("******************************************************************");
	Dev_Trace("SetBaseShipData: Debug:");
	Dev_Trace("chr id " + refCharacter.id + " chr index " + sti(refCharacter.index));
	Dev_Trace("chr nation " + GetNationNameByType(sti(refCharacter.nation)));
	Dev_Trace("chr ship type " + GetShipTypeName(refCharacter));
	Dev_Trace("chr sails num " + sti(refBaseShip.ship.upgrades.sails));
	Dev_Trace("******************************************************************");
	// <---
}
void SetGoodsInitNull(ref refCharacter)
{
	NullCharacterGoods(refCharacter);
}

// Warship. Нулим все товары у персонажа. Так уж получилось, что два одинаковых метода
void NullCharacterGoods(ref rChar)
{
	string sGood;
	if(!CheckAttribute(rChar, "Ship")) return;

	rChar.Ship.Cargo.Load = 0;

	for(i=0; i<GOODS_QUANTITY; i++)
	{
		sGood = Goods[i].Name;
		rChar.Ship.Cargo.Goods.(sGood) = 0;
	}
}
// метод рудимент от к1 видимо :)
void SetBaseFellows(object refCharacter)
{
	int i;
	string sAttName;
	aref tmpRef;

	makearef(tmpRef,refCharacter.Fellows.Companions);
	//Boyer mod
	for(i=1;i<=COMPANION_MAX;i++) {
		sAttName = "id" + i;
		tmpRef.(sAttName) = -1;
	}

	makearef(tmpRef,refCharacter.Fellows.Passengers);
	tmpRef.Quantity = 0;
	tmpRef.id1 = -1;
	tmpRef.id2 = -1;
	tmpRef.id3 = -1;
	tmpRef.id4 = -1;
	tmpRef.id5 = -1;
	tmpRef.id6 = -1;
	tmpRef.id7 = -1;
	tmpRef.id8 = -1;

	makearef(tmpRef,refCharacter.Fellows.Passengers.Officers);
	//Boyer mod
	for(i=1;i<=MAX_NUM_FIGHTERS;i++) {
		sAttName = "id" + i;
		tmpRef.(sAttName) = -1;
	}
}

// Выполняем достижение
// ===>

void PerformAchievement(string AchID, string AchStep, string LogAch)
{
	if(pchar.questTemp.Achievements.(AchID).(AchStep) != "true")
	{
		pchar.questTemp.Achievements.(AchID).(AchStep) = "true"; // Запоминаем, что достижение выполнено
		Log_Info(GetConvertStrWithReplace("Variable_CharacterUtilite_8", "Logs.txt", "#space#", " ") +LogAch+"'"); // Выводим в лог

		pchar.questTemp.Achievements.Points = sti(pchar.questTemp.Achievements.Points) + (sti(AchStep)*15); // Даем "очки достижений"
	}
}

// <===
// Items Utilite
int GetChrItemQuantity(ref _refCharacter)
{
	aref ar; makearef(ar,_refCharacter.items);
	return GetAttributesNum(ar);
}
bool GiveItem2Character(ref _refCharacter,string itemName)
{
	bool result = TakeNItems(_refCharacter,itemName,1);
	if (!result)
	{
		trace("Can't give item to character: " + itemName);
	}
	return result;
}
void TakeItemFromCharacter(ref _refCharacter,string itemName)
{
	TakeNItems(_refCharacter,itemName,-1);
}
// Warship. Просто сокращения -->
void AddItems(ref _Chr, string _ItemID, int _Num)
{
	TakeNItems(_Chr, _ItemID, _Num);
}

void RemoveItems(ref _Chr, string _ItemID, int _Num)
{
	TakeNItems(_Chr, _ItemID, -1*_Num);
}
// <-- Просто сокращения

// Warship 11.05.09 Для новой системы предметов
void GenerateAndAddItems(ref _chr, string _itemID, int _qty)
{
	int i;
	String curItemID;

	for(i = 1; i <= _qty; i++)
	{
		curItemID = GetGeneratedItem(_itemID);
		AddItems(_chr, curItemID, 1);
	}
}
bool CheckCharacterItem(ref _refCharacter,string itemName)
{
	return CheckAttribute(_refCharacter, "Items." + itemName) && (sti(_refCharacter.Items.(itemName)) > 0);
}

string CheckCharacterGeneratedItem(ref _refCharacter, string sItemBaseName)
{
	if (!CheckAttribute(_refCharacter, "Items")) { return ""; }

	aref arInventory, arItem;
	string sItem;
	makearef(arInventory, _refCharacter.Items);

	int n = GetAttributesNum(arInventory);
	for (int i = 0; i < n; i++)
	{
		arItem = GetAttributeN(arInventory, i);
		sItem = GetAttributeName(arItem);
		if (HasSubStr(sItem, sItemBaseName))
		{
			return sItem;
		}
	}

	return "";
}

int GetCharacterItem(ref _refCharacter,string itemName)
{
	if(CheckAttribute(_refCharacter,"Items."+itemName))
	{
		return sti(_refCharacter.Items.(itemName));
	}
	return 0;
}

int GetCharacterFreeItem(ref _refCharacter,string itemName)
{
	if(CheckAttribute(_refCharacter,"Items."+itemName))
	{
		int iItemQ = sti(_refCharacter.Items.(itemName));
		if(IsEquipCharacterByItem(_refCharacter, itemName) || IsEquipCharacterByMap(_refCharacter, itemName))
		{
			iItemQ = iItemQ - 1;
		}
		return iItemQ;
	}
	return 0;
}

bool ReplaceItem(ref _refTakingCharacter,ref _refGivingCharacter,string itemName)
{
	bool retVal = CheckCharacterItem(_refGivingCharacter,itemName);
	if( TakeNItems(_refTakingCharacter,itemName,1) )
		TakeNItems(_refGivingCharacter,itemName,-1);
	return retVal;
}
bool TakeNItems(ref _refCharacter, string itemName, int n)
{
	int q;
	aref arItm;

	if (Items_FindItem(itemName, &arItm) < 0)
	{
		trace("TakeNItems warning - can't find " + itemName + " item");
		return false;
	}

	if(CheckAttribute(arItm, "gold"))
	{
		if(CheckAttribute(_refCharacter,"Money"))
		{
			q = sti(_refCharacter.Money);
		}
		else
		{
			q = 0;
		}

		q += n * sti(arItm.gold);

		if(q < 0)
		{
			q = 0;
		}

		_refCharacter.Money = q;

		return true;
	}

	//блокируем получения тотемов вторично

	if(n > 0 && findsubstr(itemName, "map_part" , 0) != -1 && GetCharacterItem(_refCharacter,itemName) > 0)
	{
		return true;
	}

	// Dolphin -> генератор игрока
	if(itemName == "Bag_with_money" && n>0) // ГГ может только брать
	{
		DoQuestFunctionDelay("LooserGenerator_DopProverka", 0.2);
	}
	//<-

	int price = GetItemPrice(itemName);
	if(price == 0 &&
			itemName != "Gold" &&
			CheckAttribute(_refCharacter, "index") && 
			sti(_refCharacter.index) == GetMainCharacterIndex() && 
			IsEntity(_refCharacter) && 
			n != 0) 
	{
		string itmActionString;
		if (n > 0) itmActionString = XI_ConvertString("You take item");
		else 			 itmActionString = XI_ConvertString("You give item");

		string itmName = GetConvertStr(arItm.name, "ItemsDescribe.txt");
		Log_Info(itmActionString + ": " + itmName);

		if(n > 0) AddMsgToCharacter(_refCharacter, MSGICON_GETITEM);

		PlayStereoSound("interface\important_item.wav");
	}

	q = GetCharacterItem(_refCharacter, itemName);

	if(q + n <= 0)
	{
		DeleteAttribute(_refCharacter, "Items." + itemName);
	}
	else
	{
		if(q <= 0 && GetChrItemQuantity(_refCharacter) >= MAX_ITEM_TAKE)
		{
			return false;
		}

		_refCharacter.Items.(itemName) = q + n;
	}

	return true;
}

int GetCharacterCurrentIsland(ref _refCharacter)
{
	int curLocNum = FindLocation(_refCharacter.location);   // boal fix Characters[GetMainCharacterIndex()]    - ну-ну
	if(curLocNum<0) return -1;
	return GetIslandIdxByLocationIdx(curLocNum);
}

string GetCharacterCurrentIslandId(ref _refCharacter)
{
	int curLocNum = FindLocation(_refCharacter.location);
	if(curLocNum < 0) return "";
	int CurIdx = GetIslandIdxByLocationIdx(curLocNum);
	ref CurIsland = GetIslandByIndex(CurIdx);
	return CurIsland.id;
}
int GetIslandIdxByLocationIdx(int locIdx)
{
	// Gregg: явная привязка loc.island приоритетнее диапазона IslandsList - позволяет дозаписывать локацию в хвост массива (контора Форт-Оранжа на старых сейвах). Обратно совместимо: у обычных локаций атрибута нет.
	if (locIdx >= 0 && CheckAttribute(&Locations[locIdx], "island")) return FindIsland(Locations[locIdx].island);
	aref rootar,ar;
	makearef(rootar,Locations[0].IslandsList);
	for(int i=0; i<GetAttributesNum(rootar); i++)
	{
		ar = GetAttributeN(rootar,i);
		if (locIdx >= sti(ar.begin) && locIdx < sti(ar.end) ) //fix boal 02.02.05
		{
			return FindIsland(GetAttributeName(ar));
		}
	}
	return -1;
}

int GetCurrentLocationNation()
{
	int curLocNum = FindLocation(Characters[GetMainCharacterIndex()].location);
	if(curLocNum<0) return -1;
	return GetLocationNation(&Locations[curLocNum]);
}

// Gregg: единый выбор случайного имени/фамилии по нации (было 4 копии switch в CharacterUtilite)
// bGenerator: 0 — обычные массивы, 1 — генераторные (sEn*GenNames); bLastName: 0 — имя, 1 — фамилия.
// Нация должна быть уже нормализована вызывающим (без -1/PIRATE), иначе имя и фамилия получат разные нации.
string PickRandomNameByNation(int iNation, string sSex, int bGenerator, int bLastName)
{
	ref rArr;
	if (iNation == FRANCE)
	{
		if (bLastName) { if (bGenerator) rArr = &sFrGenFamilies; else rArr = &sFrFamilies; }
		else if (sSex != "man") { if (bGenerator) rArr = &sFrWomenGenNames; else rArr = &sFrWomenNames; }
		else { if (bGenerator) rArr = &sFrManGenNames; else rArr = &sFrManNames; }
	}
	else if (iNation == SPAIN)
	{
		if (bLastName) { if (bGenerator) rArr = &sSpGenFamilies; else rArr = &sSpFamilies; }
		else if (sSex != "man") { if (bGenerator) rArr = &sSpWomenGenNames; else rArr = &sSpWomenNames; }
		else { if (bGenerator) rArr = &sSpManGenNames; else rArr = &sSpManNames; }
	}
	else if (iNation == HOLLAND)
	{
		if (bLastName) { if (bGenerator) rArr = &sHoGenFamilies; else rArr = &sHoFamilies; }
		else if (sSex != "man") { if (bGenerator) rArr = &sHoWomenGenNames; else rArr = &sHoWomenNames; }
		else { if (bGenerator) rArr = &sHoManGenNames; else rArr = &sHoManNames; }
	}
	else
	{
		if (bLastName) { if (bGenerator) rArr = &sEnGenFamilies; else rArr = &sEnFamilies; }
		else if (sSex != "man") { if (bGenerator) rArr = &sEnWomenGenNames; else rArr = &sEnWomenNames; }
		else { if (bGenerator) rArr = &sEnManGenNames; else rArr = &sEnManNames; }
	}
	return GetRandSubString(rArr[rand(GetArraySize(rArr) - 2)]);
}

void SetRandomNameToCharacter(ref rCharacter)
{
	// LEO: номерного знака в фамилии больше нет - этого символа нет в таблице шрифта (USED_CODES=0x2070),
	//   и надпись над крабом ассертила КАЖДЫЙ кадр. Игрок его всё равно не видел: "Краб 508".
	if (rCharacter.sex == "crab") {rCharacter.name = GetConvertStrWithReplace("Variable_CharacterUtilite_1", "Names.txt", "#space#", " "); rCharacter.lastname = "" + (1+rand(998)); return;}
	int iNation = sti(rCharacter.nation);
	if (iNation == -1) iNation = PIRATE;
	while (iNation == PIRATE) { iNation = rand(MAX_NATIONS - 2); }

	string sSexN = "woman";
	if (rCharacter.sex == "man" || rCharacter.sex == "skeleton") sSexN = "man";
	rCharacter.name = PickRandomNameByNation(iNation, sSexN, 0, 0);
	rCharacter.lastname = PickRandomNameByNation(iNation, sSexN, 0, 1);
	
	/* Обновляем имена */
	/* Установка текста над головой */
	string capture1 = "(" + rCharacter.rank + ") ";
	setCharacterCapture(rCharacter, CAP_STR_NUM1, capture1, GetCharCapFontScale(), GetCharCapLevelColor(rCharacter));
	string capture2 = rCharacter.name + " " + rCharacter.lastname + " ";
	setCharacterCapture(rCharacter, CAP_STR_NUM2, capture2, GetCharCapFontScale(), argb(255,255,255,255));
	/* У основных НПС не задана специальность - присваиваем исходя из роли */
	string spec = GetIconFromFont(GetSpeciality(rCharacter));
	if(spec == "_")
	{
		spec = GetIconFromFontFromIdMainChr(rCharacter.id);
	}
	setCharacterCapture(rCharacter, CAP_STR_NUM3, spec, GetCharCapFontScale(), argb(255,255,255,255));
}

string GenerateRandomName(int iNation, string sSex)
{
	if (iNation == -1) iNation = PIRATE;
	while (iNation == PIRATE) { iNation = rand(MAX_NATIONS - 2); }

	string sname = PickRandomNameByNation(iNation, sSex, 0, 0);
	string slastname = PickRandomNameByNation(iNation, sSex, 0, 1);

	sname = sname + " " + slastname;
	return sname;
}

string GenerateRandomName_Generator(int iNation, string sSex)
{
	if (iNation == -1) iNation = PIRATE;
	while (iNation == PIRATE) { iNation = rand(MAX_NATIONS - 2); }

	string sname = PickRandomNameByNation(iNation, sSex, 1, 0);
	string slastname = PickRandomNameByNation(iNation, sSex, 1, 1);

	sname = sname + " " + slastname;
	return sname;
}

//=============================================================================
//  EQUIP SECTION
//=============================================================================
string FindCharacterItemByGroup(ref chref, string groupID)
{
 	int i, n;
	ref refItm;
    float maxValue, curValue;
    string resultItemId, itemId;
	float dmg_min, dmg_max, weight;

	// мушкеты не выбираем
    if (CheckAttribute(chref, "CanTakeMushket") && CheckAttribute(chref, "IsMushketer")) return "";

    // boal 17.06.05 офицерам даем кулаки -->
	if (groupID == BLADE_ITEM_TYPE && IsOfficer(chref) && IsEquipCharacterByItem(chref, "unarmed") && !CheckAttribute(chref, "isMusketer"))
	{
        RemoveCharacterEquip(chref, BLADE_ITEM_TYPE);
        TakeItemFromCharacter(chref, "unarmed");
	}

	// boal 17.06.05 офицерам даем кулаки <--
	maxValue = 0;
	resultItemId  = "";

	aref arInventory, arItem;
	makearef(arInventory, chref.Items);
	int inventorySize = GetAttributesNum(arInventory);

	for (i = 0; i < inventorySize; i++)
	{
		arItem = GetAttributeN(arInventory, i);
		itemId = GetAttributeName(arItem);
		refItm = ItemsFromID(itemId);

		if (!CheckAttribute(refItm, "groupID")) continue;
		if (refItm.groupID != groupID) continue;

		if (groupID == GUN_ITEM_TYPE)
		{
			if (!CheckAttribute(refItm, "chargeQ")) continue;
			n = sti(refItm.chargeQ);

			if ((n >= 2) && !IsCharacterPerkOn(chref, "Gunman")) continue;
			if ((n >= 4) && !IsCharacterPerkOn(chref, "GunProfessional")) continue;

			curValue = GetItemPrice(itemId);
			if (curValue > maxValue)
			{
			    maxValue = curValue;
			    resultItemId = itemId;
			}

			continue;
		}

		// boal 08.10.04 броню офицерам -->
		if (groupID == CIRASS_ITEM_TYPE)
		{
			if (!IsCharacterPerkOn(chref, "Ciras")) continue;

			if (!CheckAttribute(refItm, "CirassLevel"))
			{
				continue;
			}

			curValue = sti(refItm.CirassLevel);
			if (curValue > maxValue)
			{
			    maxValue = curValue;
			    resultItemId = refItm.id;
			}

			continue;
		}
		// boal 08.10.04 броню офицерам <--

		// Lugger -->
		if (groupID == BACKPACK_ITEM_TYPE)
		{
			if (!CheckAttribute(refItm, "BackPackWeight"))
			{
				continue;
			}

			curValue = sti(refItm.BackPackWeight);
			if (curValue > maxValue)
			{
			    maxValue = curValue;
			    resultItemId = refItm.id;
			}

			continue;
		}
		// Lugger <--

		// перебор на лучшую саблю
		if (groupID == BLADE_ITEM_TYPE)
		{
			GetBladeParams(itemId, &dmg_min, &dmg_max, &weight);

			// формула лучшего выбора
			curValue = (dmg_min * 3 + (dmg_max * GetCharacterSkill(chref, refItm.FencingType)) / SKILL_MAX) / GetEnergyBladeDrain(weight);// + stf(refItm.piercing) + stf(refItm.block);
			if (curValue > maxValue)
			{
			    maxValue = curValue;
			    resultItemId = itemId;
			}

			continue;
		}

		return refItm.id;
	}

	if (resultItemId != "")
	{
        return resultItemId;
	}

	// boal 17.06.05 офицерам даем кулаки -->
	if (groupID == BLADE_ITEM_TYPE && IsOfficer(chref) && sti(chref.index) != GetMainCharacterIndex() && !CheckAttribute(chref, "isMusketer"))
	{
        GiveItem2Character(chref, "unarmed");
        EquipCharacterByItem(chref, "unarmed");
	}

	// boal 17.06.05 офицерам даем кулаки <--
	return "";  //ничего не делать далее
}

bool IsEquipCharacterByItem(ref chref, string itemID)
{
	aref arEquip;
	makearef(arEquip, chref.equip);
	int q = GetAttributesNum(arEquip);
	for(int i=0; i < q; i++) {
		if(GetAttributeValue(GetAttributeN(arEquip,i)) == itemID) {
			return true;
		}
	}
	return false;
}

bool IsEquipCharactersByItem(ref chref, string itemID)
{
	int 	iOfficer = -1;
	ref 	rItem, sld;
	string  sKind = "";

	if (IsMainCharacter(chref)) // ГГ и его офицеры
	{
		if(IsEquipCharacterByItem(pchar, itemID)) return true;
		rItem = ItemsFromID(itemID);
		if(CheckAttribute(rItem, "kind"))
		{
			sKind = rItem.kind;
			if(sKind == "fighter")
			{
				return false;
			}
			else
			{
				iOfficer = sti(pchar.Fellows.Passengers.(sKind));
				if(iOfficer != -1)
				{
					return IsEquipCharacterByItem(&characters[iOfficer], itemID);
				}
			}
			return false;
		}
		else
		{
			for (int io = 0; io < GetNotQuestPassengersQuantity(chref); io++)
			{
				iOfficer = GetNotQuestPassenger(chref, io);
				if(iOfficer != -1)
				{
					sld = GetCharacter(iOfficer);
					if(isOfficerInShip(sld, true))
					{
						if(IsEquipCharacterByItem(sld, itemID)) return true;
					}
				}
			}
			return false;
		}
	}
	return IsEquipCharacterByItem(chref, itemID);
}

// --> ugeen - проверяем, есть ли карта в атласе     18.06.09
bool IsEquipCharacterByMap(ref chref, string itemID)
{
	aref arEquip;
	string groupID = MAPS_ITEM_TYPE;

	makearef(arEquip,chref.equip.(groupID));
	int q = GetAttributesNum(arEquip);
	for(int i=0; i<q; i++)
	{
		if(GetAttributeValue(GetAttributeN(arEquip,i))==itemID) return true;
	}

	return false;
}
// получить суммарный вес экипированных предметов в зависимости от группы -> нужно для атласа карт
float GetEquippedItemsWeight(ref chref, string groupID)
{
	string  itemID;
    ref     itm;
	float 	fEquipWeight = 0.0;

	aref arInventory, arItem;
	makearef(arInventory, chref.Items);
	int inventorySize = GetAttributesNum(arInventory);

	for (int i = 0; i < inventorySize; i++)
	{
		arItem = GetAttributeN(arInventory, i);
		itemID = GetAttributeName(arItem);
		itm = ItemsFromID(itemID);

		if (CheckAttribute(itm, "ID"))
		{
			if (groupID == MAPS_ITEM_TYPE)
			{
				if (!CheckAttribute(itm, "mapSpecial") && IsEquipCharacterByMap(chref, itemID))
				{
					fEquipWeight += GetItemWeight(itemID);
				}
			}
			else
			{
				if (IsEquipCharacterByItem(chref, itemID))
				{
					fEquipWeight += GetItemWeight(itemID);
				}
			}
		}
	}

	return fEquipWeight;
}
// <-- ugeen
string GetCharacterEquipByGroup(ref chref, string groupID)
{
	if( CheckAttribute(chref,"equip."+groupID) ) {
		return chref.equip.(groupID);
	}
	return "";
}

string GetCharacterEquipPictureByGroup(ref chref, string groupID)
{
	string sItem = GetCharacterEquipByGroup(chref, groupID);
	int index = FindItem(sItem);
	if (index < 0)
	{
		return "";
	}

	if (sItem == "spyglass5")
	{
		Items[index].picIndex = 4;
	}
	return groupID + Items[index].picIndex;
}

void RemoveCharacterEquip(ref chref, string groupID)
{
	// LEO: АБУЗ-ФИКС - снятие ЛЮБОЙ экипировки (оберег/подзорка/кираса...) звало SetNewModelToChar, а тот шлёт
	//   MSG_CHARACTER_SETGUN: движок пере-выдаёт ствол и сбрасывает состояние перезарядки в "заряжен". В бою это
	//   мгновенная перезарядка огнестрела по кругу (снял-надел оберег). Запоминаем прогресс перезарядки и
	//   возвращаем после смены модели (как штатное сохранение chargestage при смене стволов, CharacterUtilite.c:2947).
	bool bLeoHasChrg = CheckAttribute(chref, "chr_ai.charge");
	float fLeoChrg = 0.0;
	string sLeoChrgPrc = "0";
	if (bLeoHasChrg) fLeoChrg = stf(chref.chr_ai.charge);
	if (CheckAttribute(chref, "chr_ai.chargeprc")) sLeoChrgPrc = chref.chr_ai.chargeprc;

	DeleteAttribute(chref,"equip."+groupID);
	SetEquipedItemToCharacter(chref,groupID,"");
	SetNewModelToChar(chref);

	if (bLeoHasChrg)
	{
		chref.chr_ai.charge = fLeoChrg;      // недозаряженный ствол остаётся недозаряженным
		chref.chr_ai.chargeprc = sLeoChrgPrc;
	}
	ResetSummonSkillCache(chref); // LEO: сняли вещь - бонусы навыков пересчитать (кэш BakSkill отдавал старые)
}

void RemoveOfficerEquip(ref chref, string groupID)
{
	string sItemID = chref.equip.(groupid);

	DeleteAttribute(chref,"equip."+groupID);
	SetEquipedItemToCharacter(chref,groupID,"");
	TakeItemFromCharacter(chref, sItemID);
	GiveItem2Character(pchar, sItemID);
	SetNewModelToChar(chref);
}

void SetEquipedItemToCharacter(ref chref, string groupID, string itemID)
{
	object emptyItm;
	aref arItm;
	string modelName = "";
	makearef(arItm,emptyItm);
 	int itemNum; // boal 23.01.2004

	if(itemID!="")
	{
		if( !CheckCharacterItem(chref,itemID) ) return;
		itemNum = Items_FindItem(itemID,&arItm);// boal 23.01.2004
	}

	switch(groupID)
	{
	case SPYGLASS_ITEM_TYPE:
		if(CheckAttribute(arItm,"id"))
		{
			setTelescopeInitParameters(arItm);
		}
	break;
    // boal -->
    case CIRASS_ITEM_TYPE:
        if (CheckAttribute(chref, "HeroModel")) // все, у кого есть что одеть
        {
            if (CheckAttribute(arItm, "model"))
            {
                chref.model = GetSubStringByNum(chref.HeroModel, sti(arItm.model));
                chref.cirassId = itemNum;
            }
            else
            {
                chref.model = GetSubStringByNum(chref.HeroModel, 0);
                DeleteAttribute(chref, "cirassId");
            }
            chref.model = CheckForMushketerAni(chref);
        }
        else
        {
            // тут анализ модели офицера или пирата
            if(CheckAttribute(arItm, "model"))
            {
                chref.cirassId = itemNum;
            }
            else
            {
                DeleteAttribute(chref, "cirassId");
            }
        }
		ChangeWhisperHeroModel();
        SetNewModelToChar(chref);//boal
	break;
	
	case SUIT_ITEM_TYPE:
        if (CheckAttribute(chref, "HeroModel")) // все, у кого есть что одеть
        {
            // Gregg: в скафандре модель не трогаем - иначе он слетает, а анимация
            // "armor" остаётся на обычной модели. Кирасная ветка это уже умеет
            // (CheckForCirass, characters.c), костюмная - нет. Гейт нужен здесь, а не
            // только в интерфейсе: комплекты экипировки (ReEquipCharacter, items.c)
            // зовут EquipCharacterByItem напрямую, и "suit" входит в их список групп.
            if (chref.model != "protocusto")
            {
                if (CheckAttribute(arItm, "model"))
                {
                    chref.model = GetSubStringByNum(chref.HeroModel, sti(arItm.model));
                }
                else
                {
                    chref.model = GetSubStringByNum(chref.HeroModel, 0);
                }
                chref.model = CheckForMushketerAni(chref);
            }
        }
		ChangeWhisperHeroModel();
        SetNewModelToChar(chref);//boal
	break;

	case PATENT_ITEM_TYPE:
        if(CheckAttribute(arItm,"quest"))
        {
            DoQuestCheckDelay(arItm.quest, 1.0);
            chref.EquipedPatentId = itemNum; // boal текущий патент
        }
        else
        {
            DeleteAttribute(chref, "EquipedPatentId");
        }
    break;
    // boal <--
	case GUN_ITEM_TYPE:
		if(CheckAttribute(arItm,"model"))	{modelName = arItm.model;}
		SendMessage(chref,"ls",MSG_CHARACTER_SETGUN,modelName);
		if(itemID != "")
		{
			LAi_SetCharacterDefaultBulletType(chref);
			if(CheckAttribute(chref,"chr_ai.sGun") && itemID != chref.chr_ai.sGun) LAi_GunSetUnload(chref);
		}
		else
		{
			if(CheckAttribute(chref,"chr_ai.sGun"))			DeleteAttribute(chref,"chr_ai.sGun");
			if(CheckAttribute(chref,"chr_ai.bullet"))		DeleteAttribute(chref,"chr_ai.bullet");
			if(CheckAttribute(chref,"chr_ai.gunpowder"))	DeleteAttribute(chref,"chr_ai.gunpowder");
			if(CheckAttribute(chref,"chr_ai.charge_max")) 	DeleteAttribute(chref,"chr_ai.charge_max");
			if(CheckAttribute(chref,"chr_ai.chargeprc")) 	DeleteAttribute(chref,"chr_ai.chargeprc");
		}
	break;

	case BLADE_ITEM_TYPE:
		float liveTime = 0.1;
		int colors = argb(64, 64, 64, 64);
		int colore = argb(0, 32, 32, 32);
		if(CheckAttribute(arItm,"model"))	{modelName = arItm.model;}
		if(CheckAttribute(arItm, "blade.time"))	{liveTime = stf(arItm.blade.time);}
		if(CheckAttribute(arItm, "blade.colorstart"))	{colors = sti(arItm.blade.colorstart);}
		if(CheckAttribute(arItm, "blade.colorend"))	{colore = sti(arItm.blade.colorend);}
		SendMessage(chref, "llsfll", MSG_CHARACTER_SETBLADE, 0, modelName, liveTime, colors, colore);

		if (CheckAttribute(arItm,"special")) SetWeaponsSpecials(chref,arItm);
		else
		{
			UnsetSpecialAttributes(chref);
		}

		if (itemID != "")
		{
			float dmg_min, dmg_max, weight;
			GetBladeParams(itemID, &dmg_min, &dmg_max, &weight);

			LAi_BladeSetDamageMin(chref, dmg_min);
			LAi_BladeSetDamageMax(chref, dmg_max);
			LAi_BladeEnergyType(chref, GetEnergyBladeDrain(weight));  // энергоемкость от веса
		}
		else
		{
			LAi_BladeSetDamageMin(chref, 0.0);
			LAi_BladeSetDamageMax(chref, 0.0);
		}

		if(CheckAttribute(arItm,"piercing"))
		{	LAi_BladeSetPiercing(chref,stf(arItm.piercing)*0.01);
		} else
		{	LAi_BladeSetPiercing(chref,0.0);
		}
		if(CheckAttribute(arItm,"block"))
		{	LAi_BladeSetBlock(chref,stf(arItm.block)*0.01);
		} else
		{	LAi_BladeSetBlock(chref,0.0);
		}
		// boal -->
		if(CheckAttribute(arItm,"FencingType"))
		{	LAi_BladeFencingType(chref, arItm.FencingType);
		} else
		{	LAi_BladeFencingType(chref, "Fencing");
		}
		// boal <--
	break;
	// --> ugeen 18.06.09   - увеличиваем счетчик карт в атласе
	case MAPS_ITEM_TYPE:
		if(CheckAttribute(chref, "MapsAtlasCount"))
		{
			if(CheckAttribute(arItm, "MapIsland") && arItm.id != "map_LSC")//фикс - карта ГПК не входит в сумму
			{
				chref.MapsAtlasCount = sti(chref.MapsAtlasCount) + 1;
				if(sti(chref.MapsAtlasCount) == MAPS_IN_ATLAS && !CheckCharacterPerk(chref, "MapMaker"))  // даем скрытый перк если собрали все карты островов
				{
					SetCharacterPerk(chref, "MapMaker");
					UnlockAchievement("AchMapMaker", 3);
				}
			}
		}
	break;
	case AMMO_ITEM_TYPE:
		if(CheckAttribute(arItm, "id")) chref.curammo = arItm.id; 
		else trace("БАГ! Нет айди у боеприпаса. SetEquipedItemToCharacter(ref chref, string groupID, string itemID)" + chref.id + "|" + groupID + "|" + itemID);
	break;
	// <-- ugeen
	}
}

void UnsetSpecialAttributes(ref chr)
{
	chr.chr_ai.special.valueBB = 0;
	chr.chr_ai.special.valueCrB = 0;
	chr.chr_ai.special.valueCB = 0;
	chr.chr_ai.special.valueSS = 0;
	chr.chr_ai.special.valueStS = 0;
	chr.chr_ai.special.valueT = 0;
	chr.chr_ai.special.valueB = 0;
	chr.chr_ai.special.valueP = 0;
	chr.chr_ai.special.valueV = 0;
}

void SetWeaponsSpecials(ref chr, ref arItm)
{
	UnsetSpecialAttributes(chr);
	if (CheckAttribute(arItm,"special.valueBB"))
	{
		chr.chr_ai.special.valueBB = sti(arItm.special.valueBB);
	}
	if (CheckAttribute(arItm,"special.valueCrB"))
	{
		chr.chr_ai.special.valueCrB = sti(arItm.special.valueCrB);
	}
	if (CheckAttribute(arItm,"special.valueCB"))
	{
		chr.chr_ai.special.valueCB = sti(arItm.special.valueCB);
	}
	if (CheckAttribute(arItm,"special.valueSS"))
	{
		chr.chr_ai.special.valueSS = sti(arItm.special.valueSS);
	}
	if (CheckAttribute(arItm,"special.valueStS"))
	{
		chr.chr_ai.special.valueStS = sti(arItm.special.valueStS);
	}
	if (CheckAttribute(arItm,"special.valueT"))
	{
		chr.chr_ai.special.valueT = sti(arItm.special.valueT);
	}
	if (CheckAttribute(arItm,"special.valueB"))
	{
		chr.chr_ai.special.valueB = sti(arItm.special.valueB);
	}
	if (CheckAttribute(arItm,"special.valueP"))
	{
		chr.chr_ai.special.valueP = sti(arItm.special.valueP);
	}
	if (CheckAttribute(arItm,"special.valueV"))
	{
		chr.chr_ai.special.valueV = sti(arItm.special.valueV);
	}
}

// коэф траты энергии от веса сабли
float GetEnergyBladeDrain(float _weight)
{
	return _weight / 9.0 + 0.4;
}

void EquipCharacterByItem(ref chref, string itemID)
{
	aref arItm;

	if( !CheckCharacterItem(chref, itemID) ) return;
	if( Items_FindItem(itemID, &arItm)<0 )	return;
	if( !CheckAttribute(arItm, "groupID") ) return;

	if(chref.id == "pet_crab" && itemID != "unarmed")
	{
		TakeItemFromCharacter(chref, "unarmed");
		GiveItem2Character(chref, "unarmed");
		itemID = "unarmed";
	}

	string groupName = arItm.groupID;

	if (groupName == BLADE_ITEM_TYPE && CheckAttribute(chref, "DontChangeBlade")) return;
	if (groupName == GUN_ITEM_TYPE && CheckAttribute(chref, "DontChangeGun")) return;
	if (itemID == "mushket2x2" && chref.id != "OffMushketer") return;

	if(groupName != MAPS_ITEM_TYPE) // ugeen - для атласа карт  18.06.09
	{
		string oldItemID = GetCharacterEquipByGroup(chref, groupName);
		if(oldItemID==itemID) return;
	}

	if (findsubstr(chref.model.animation, "mushketer" , 0) != -1)
	{
		if(groupName == BLADE_ITEM_TYPE && itemID != "unarmed") return;

		if(chref.index != GetMainCharacterIndex())
		{
			if (chref.id == "OffMushketer")
			{
				if (groupName == GUN_ITEM_TYPE && itemID != "mushket2x2") return;
			}
			else
			{
				if (groupName == GUN_ITEM_TYPE && !isMushket(itemID)) return; // Dolphin
			}
		}
	}
	else
	{
		if (groupName == GUN_ITEM_TYPE && isMushket(itemID)) return; // Dolphin

		// Dolphin -> 2x стволку пока не даем
	}

	if(groupName != MAPS_ITEM_TYPE) // ugeen  18.06.09
	{
		chref.equip.(groupName) = itemID;
	}
	else
	{
		if (!CheckAttribute(arItm,"mapSpecial"))
		{
			chref.equip.(groupName).(itemID) = itemID;
		}
	}
	if(IsEntity(chref))
	{	SetEquipedItemToCharacter(chref, groupName, itemID);
	}
	if(groupName==GUN_ITEM_TYPE && sti(chref.index)==GetMainCharacterIndex())
	{	
		if(CheckAttribute(chref, "chargestage." + itemID)) chref.chr_ai.charge = stf(chref.chargestage.(itemID));
		else LAi_GunSetUnload(chref);
	}
	if (CheckAttribute(arItm, "HeadAccessory"))
	{
		chref.HeadAccessory = arItm.HeadAccessory;
		SetNewModelToChar(chref);
	}
	ResetSummonSkillCache(chref); // LEO: надели вещь - бонусы навыков пересчитать (кэш BakSkill отдавал старые)
	// boal -->
	// boal <--

	if (groupName == BOOK_ITEM_TYPE && IsMainCharacter(chref)) // Книги, экипировка - Gregg
	{
		string sBook = arItm.id;
		if (!CheckAttribute(chref, "books." + sBook))
		{
			chref.books.(sBook) = BookReadTime(sBook);
		}

		if (sti(chref.books.(sBook)) > 0)
		{
			chref.equip.book = sBook;
			Log_Info(GetConvertStrWithReplace("Variable_CharacterUtilite_9", "Logs.txt", "#space#", " ") + chref.books.(sBook) + GetConvertStrWithReplace("Variable_CharacterUtilite_10", "Logs.txt", "#space#", " "));
		}
	}
}

bool CheckForBookReady(string book)
{
	if (CheckAttribute(pchar,"books."+book)) return true;
	return false;
}

string RegenerateBook(int tier)
{
	string book = "";
	for (int i = 0; i < 5; i++)
	{
		book = GetRandomBookbyTier(tier);
		if (!CheckForBookReady(book)) return book;
	}
	return book;
}

// LEO: EquipOfficerByItem удалена - мёртвая (ни одного вызова во всём моде) и сломанная: читала
// arItm.groupID до заполнения arItm, а строка Items_FindItem, которая его заполняет, закомментирована
// ниже по телу. Первый же вызов словил бы "uninitialized aref". Её работу делает EquipCharacterByItem.

void ChangeWhisperHeroModel()
{
	if (startherotype == 2)
	{
		bool isMush = false;
		if (findsubstr(PChar.model, "_mush" , 0) != -1)
		{
			PChar.model = FindStringBeforeChar(PChar.model, "_mush");
			isMush = true;
		}
		if(IsEquipCharacterByItem(pchar, "hatWhisper"))
		{
			if (Pchar.model=="PGG_Whisper_0_NoHat")
			{
				Pchar.model="PGG_Whisper_0";
			}
			if (Pchar.model=="PGG_Whisper_1_NoHat")
			{
				Pchar.model="PGG_Whisper_1";
			}
			if (Pchar.model=="PGG_Whisper_2_NoHat")
			{
				Pchar.model="PGG_Whisper_2";
			}
			if (Pchar.model=="PGG_Whisper_3_NoHat")
			{
				Pchar.model="PGG_Whisper_3";
			}
			if (Pchar.model=="PGG_Whisper_4_NoHat")
			{
				Pchar.model="PGG_Whisper_4";
			}
			if (Pchar.model=="PGG_Whisper_5_NoHat")
			{
				Pchar.model="PGG_Whisper_5";
			}
			if (Pchar.model=="PGG_Whisper_5_Cirass_NoHat")
			{
				Pchar.model="PGG_Whisper_5_Cirass";
				if (CheckAttribute(pchar, "Whisper.NanoCostume"))	Pchar.model="PGG_Whisper_5";
			}
			if (Pchar.model=="PGG_Whisper_6_NoHat")
			{
				Pchar.model="PGG_Whisper_6";
			}
			if (Pchar.model=="PGG_Whisper_7_NoHat")
			{
				Pchar.model="PGG_Whisper_7";
			}
			if (Pchar.model=="PGG_Whisper_8_NoHat")
			{
				Pchar.model="PGG_Whisper_8";
			}
			if (isMush)
			{
				Pchar.model = Pchar.model + "_mush";
			}

			if (CheckAttribute(pchar, "Whisper.NanoCostume"))
			{
				pchar.HeroModel  = "PGG_Whisper_0,PGG_Whisper_1,PGG_Whisper_2,PGG_Whisper_3,PGG_Whisper_4,PGG_Whisper_5,PGG_Whisper_6,PGG_Whisper_7,PGG_Whisper_8";
			}
			else
			{
				pchar.HeroModel  = "PGG_Whisper_0,PGG_Whisper_1,PGG_Whisper_2,PGG_Whisper_3,PGG_Whisper_4,PGG_Whisper_5_Cirass,PGG_Whisper_6,PGG_Whisper_7,PGG_Whisper_8";
			}
			DeleteAttribute(pchar,"Whisper.Equipped");
			SetNewModelToChar(pchar);
		}
		else
		{
			if (Pchar.model=="PGG_Whisper_0")
			{
				Pchar.model="PGG_Whisper_0_NoHat";
			}
			if (Pchar.model=="PGG_Whisper_1")
			{
				Pchar.model="PGG_Whisper_1_NoHat";
			}
			if (Pchar.model=="PGG_Whisper_2")
			{
				Pchar.model="PGG_Whisper_2_NoHat";
			}
			if (Pchar.model=="PGG_Whisper_3")
			{
				Pchar.model="PGG_Whisper_3_NoHat";
			}
			if (Pchar.model=="PGG_Whisper_4")
			{
				Pchar.model="PGG_Whisper_4_NoHat";
			}
			if (Pchar.model=="PGG_Whisper_5")
			{
				Pchar.model="PGG_Whisper_5_NoHat";
			}
			if (Pchar.model=="PGG_Whisper_5_Cirass")
			{
				Pchar.model="PGG_Whisper_5_Cirass_NoHat";
				if (CheckAttribute(pchar, "Whisper.NanoCostume"))	Pchar.model="PGG_Whisper_5_NoHat";
			}
			if (Pchar.model=="PGG_Whisper_6")
			{
				Pchar.model="PGG_Whisper_6_NoHat";
			}
			if (Pchar.model=="PGG_Whisper_7")
			{
				Pchar.model="PGG_Whisper_7_NoHat";
			}
			if (Pchar.model=="PGG_Whisper_8")
			{
				Pchar.model="PGG_Whisper_8_NoHat";
			}
			if (isMush)
			{
				Pchar.model = Pchar.model + "_mush";
			}
			if (CheckAttribute(pchar, "Whisper.NanoCostume"))
			{
				pchar.HeroModel  = "PGG_Whisper_0_NoHat,PGG_Whisper_1_NoHat,PGG_Whisper_2_NoHat,PGG_Whisper_3_NoHat,PGG_Whisper_4_NoHat,PGG_Whisper_5_NoHat,PGG_Whisper_6_NoHat,PGG_Whisper_7_NoHat,PGG_Whisper_8_NoHat";
			}
			else
			{
				pchar.HeroModel  = "PGG_Whisper_0_NoHat,PGG_Whisper_1_NoHat,PGG_Whisper_2_NoHat,PGG_Whisper_3_NoHat,PGG_Whisper_4_NoHat,PGG_Whisper_5_Cirass_NoHat,PGG_Whisper_6_NoHat,PGG_Whisper_7_NoHat,PGG_Whisper_8_NoHat";
			}
			pchar.Whisper.Equipped = true;
			SetNewModelToChar(pchar);
		}
	}
}

void ExecuteCharacterEquip(ref chref)
{
	stmp = GetCharacterEquipByGroup(chref,BLADE_ITEM_TYPE);
	if(stmp!="")	{SetEquipedItemToCharacter(chref, BLADE_ITEM_TYPE, stmp);}
	string stmp = GetCharacterEquipByGroup(chref,GUN_ITEM_TYPE);
	if(stmp!="")	{SetEquipedItemToCharacter(chref, GUN_ITEM_TYPE, stmp);}
}

bool IsCanEquiping(ref chref, string equiping_group)
{
	if( CheckAttribute(chref,"equip.disabled_group."+equiping_group)
		&& sti(chref.equip.disabled_group.(equiping_group))==true ) return false;
	return true;
}

void EnableEquip(ref chref, string equiping_group, bool enable)
{
	if(enable)
	{	if(equiping_group=="")
		{	DeleteAttribute(chref,"equip.disabled_group");
		}
		else
		{	DeleteAttribute(chref,"equip.disabled_group."+equiping_group);
		}
	}
	else
	{	if(equiping_group=="")
		{
			string stmp;
			stmp = GUN_ITEM_TYPE;		chref.equip.disabled_group.(stmp) = true;
			stmp = BLADE_ITEM_TYPE;		chref.equip.disabled_group.(stmp) = true;
			stmp = SPYGLASS_ITEM_TYPE;	chref.equip.disabled_group.(stmp) = true;
		}
		else
		{
			chref.equip.disabled_group.(equiping_group) = true;
		}
	}
}
///  репутация ГГ 06/06/06 boal new concept -->
//изменить репутацию персонажа в зависимости от текущей репутации.
//минус для плохого это рост в плюс
bool IsEquipCharacterByArtefact(ref chref, string itemID)
{
	if (IsEquipCharactersByItem(chref, itemID)) return true;
	return false;
}

bool IsCharacterEquippedArtefact(ref rChar, string itemID)
{
	int 	iOfficer = -1;
	ref 	rItem, sld;
	string  sKind = "";
	
	if (IsMainCharacter(rChar)) // ГГ и его офицеры 
	{
		if(IsEquipCharacterByArtefact(pchar, itemID)) return true;
		rItem = ItemsFromID(itemID);
		if(CheckAttribute(rItem, "kind")) 
		{
			sKind = rItem.kind;
			if(sKind == "fighter")
			{
				for(int i = 1; i < MAX_NUM_FIGHTERS; i++)
				{		
					iOfficer = GetOfficersIndex(pchar, i); 
					if(iOfficer != -1)
					{
						if(IsEquipCharacterByArtefact(&characters[iOfficer], itemID)) return true;						
					}
				}	
			}
			else
			{
				iOfficer = sti(pchar.Fellows.Passengers.(sKind));
				if(iOfficer != -1)
				{
					return IsEquipCharacterByArtefact(&characters[iOfficer], itemID);
				}
			}	
			return false;
		}	
		else
		{
			for (int io = 0; io < GetNotQuestPassengersQuantity(rChar); io++)
			{
				iOfficer = GetNotQuestPassenger(rChar, io);
				if(iOfficer != -1)
				{
					sld = GetCharacter(iOfficer);
					if(isOfficerInShip(sld, true))
					{
						if(IsEquipCharacterByArtefact(sld, itemID)) return true;
					}					
				}
			}
			return false;
		}	
	}
	// все прочие (компаньоны, враги и т.п.)
	return IsEquipCharacterByArtefact(rChar, itemID);
}

float isEquippedArtefactUse(ref rChar, string sItem, float fOff, float fOn)
{
	if (IsEquipCharactersByItem(rChar, sItem)) return fOn;
	return fOff;
}

float isEquippedAmuletUse(ref rChar, string sItem, float fOff, float fOn)
{
	if(IsEquipCharacterByArtefact(rChar, sItem)) return fOn;	
	return fOff;
}

int ChangeCharacterReputationToNeutral(ref chref, float incr)//приближает к нейтралу
{
	int curVal = REPUTATION_NEUTRAL;
	if (CheckAttribute(chref,"reputation") ) curVal = stf(chref.reputation);

	if (curVal > REPUTATION_NEUTRAL) incr = -incr;
	return ChangeCharacterReputation(chref , incr);
}

int ChangeCharacterReputation(ref chref, float incr)
{
	if (CheckAttribute(chref, "GenQuest.ReputationNotChange")) return sti(chref.reputation);
	float prevVal = REPUTATION_NEUTRAL;
	if (CheckAttribute(chref,"reputation")) prevVal = stf(chref.reputation);

	float newVal = prevVal + incr;
	if (newVal<REPUTATION_MIN) newVal = REPUTATION_MIN;
	if (newVal>REPUTATION_MAX) newVal = REPUTATION_MAX;
	chref.reputation = newVal;

	if (sti(chref.index) != GetMainCharacterIndex()) return makeint(newVal);//информирование только про ГГ

	LogReputationChange(makeint(newVal) - makeint(prevVal), makeint(newVal)); // дробные изменения логируются только при смене целого значения

	string prevName = GetReputationName(makeint(prevVal));
	string newName = GetReputationName(makeint(newVal));
	if (prevName != newName)
	{
		string outString = XI_ConvertString("Your reputation");
		if (incr > 0) {outString += XI_ConvertString("increase");}
			else	{outString += XI_ConvertString("decrease");}
		outString += " " + XI_ConvertString("to") + " " + XI_ConvertString(newName);
		Log_SetStringToLog(outString);
	}

	return makeint(newVal);
}

void UpdateFame()	//метод вызывается ежедневно, уменьшает значение крайних репутаций - эффект забывания. Обычный моряк не меняется вообще
{
	if (sti(pchar.reputation) < (REPUTATION_NEUTRAL - 10))
	{
		ChangeCharacterReputation(pchar, (MOD_SKILL_ENEMY_RATE*3 / 40.0));//плохое забывается медленнее
	}
	if (sti(pchar.reputation) > (REPUTATION_NEUTRAL + 10))
	{
		ChangeCharacterReputation(pchar, (-MOD_SKILL_ENEMY_RATE*3 / 20.0));
	}
}

bool Character_IsAbordageEnable(ref rCharacter)
{
	if (CheckAttribute(rCharacter, "AlwaysFriend")) return false; // boal
	if (CheckAttribute(rCharacter, "Abordage.Enable")) { return sti(rCharacter.Abordage.Enable); }
	return true;
}

void Character_SetAbordageEnable(ref rCharacter, bool bEnable)
{
	rCharacter.Abordage.Enable = bEnable;
}

void Character_SetCompanionEnemyEnable(ref rCharacter, bool bEnable)
{
	rCharacter.CompanionEnemyEnable = bEnable;
}

void AddMsgToCharacter(ref chref, int nMsg)
{
	string msgName = "msg"+nMsg;
	bool bStartEvent = !CheckAttribute(chref,"MessageIcons."+msgName);
	chref.MessageIcons.(msgName).pic = nMsg;
	chref.MessageIcons.(msgName) = MSGICON_ACTIVE_TIME;
	if(bStartEvent) PostEvent("evnt_MsgIconTick",1000,"ll",nMsg,sti(chref.index));
}

void DelMsgFromCharacter(ref chref, int nMsg)
{
	DeleteAttribute(chref,"MessageIcons.msg"+nMsg);
}

void proc_MsgIconTick()
{
	int nMsg = GetEventData();
	int chrIdx = GetEventData();
	if(DialogRun!=0) {
		PostEvent("evnt_MsgIconTick",1000,"ll",nMsg,chrIdx);
		return;
	}
	ref chref = GetCharacter(chrIdx);
	string msgName = "msg"+nMsg;
	int nTime = 0;

	if( CheckAttribute(chref,"MessageIcons."+msgName) )
	{
		nTime = sti(chref.MessageIcons.(msgName));
		if(nTime>0)
		{
			chref.MessageIcons.(msgName) = nTime-1;
			PostEvent("evnt_MsgIconTick",1000,"ll",nMsg,chrIdx);
			return;
		}
		DelMsgFromCharacter(chref,nMsg);
	}
}
 // to_do
int GetCharacterReputation(aref chr, int iNation)
{
	int iVal = 0;
	switch (iNation)
	{
		case 0:
			iVal = sti(chr.reputation.england);
		break;

		case 1:
			iVal = sti(chr.reputation.france);
		break;

		case 2:
			iVal = sti(chr.reputation.spain);
		break;

		case 3:
			iVal = sti(chr.reputation.holland);
		break;

		case 4:
			iVal = sti(chr.reputation.pirate);
		break;

		case 5:
			iVal = sti(chr.reputation.smuggler);
		break;

		case 6:
			iVal = sti(chr.reputation.trader);
		break;
	}

	return iVal;
}

bool isPrisonedChar(aref chr)
{
	if(CheckAttribute(chr,"prisoned"))
	{
		if(sti(chr.prisoned) == 1)
		{
			return true;
		}
	}
	return false;
}

bool CheckForRank(aref chr, int iRank)
{
	if(CheckAttribute(chr, "rank"))
	{
		if(sti(chr.rank) >= iRank)
		{
			return true;
		}
	}
	return false;
}

string  Get_My_Cabin()
{
	return Pchar.SystemInfo.CabinType;
}

string  Get_My_Cabin_Pic()
{
    int  i;

    i = FindLocation(Pchar.SystemInfo.CabinType);
    if (i != -1)
    {
    	return   Locations[i].image;
    }
	return "";
}
bool isShipInside(string _id)
{
    bool   ret = false;
    if (_id == Get_My_Cabin() || _id == "My_Deck_Medium" || _id == "My_Campus" || _id == "My_Deck" || _id == "Deck_Near_Ship")
    {
        ret = true;
        if (CheckAttribute(pchar, "GenQuest.DestroyPirate") && CheckAttribute(pchar, "GenQuest.CaptainId"))
		{
			if (pchar.GenQuest.CaptainId == "MQPirate")
			{
				if (!CheckQuestAttribute("Munity", "Deads")) ret = false;
			}
		}
    }
    return ret;
}
void  Set_My_Cabin()
{
    int     n,i;
    string  sTemp, newCab;
    ref     rShip;

    int nShipType = GetCharacterShipType(pchar);
	if (nShipType == SHIP_NOTUSED)
	{
        newCab = "My_Cabin";
	}
	else
	{
	    rShip = GetRealShip(nShipType);
	    newCab = "My_" + rShip.CabinType;  // превратим из каюты типа корабля
	}

    if (Pchar.SystemInfo.CabinType != newCab)
    {
        if (Pchar.SystemInfo.CabinType != "")
        {
            // переселить предметы
            ref     loc, locTo;
            aref    arFromBox;
            aref    curItem;
	        string  attr;

            loc   = &locations[FindLocation(Pchar.SystemInfo.CabinType)];
            locTo = &locations[FindLocation(newCab)];
            locTo.box1.money = 0;
            for (n = 1; n <= 4; n++)
            {
                sTemp = "box" + n;

                if (CheckAttribute(loc, sTemp + ".money"))
                {
                    locTo.box1.money = sti(locTo.box1.money) + sti(loc.(sTemp).money);
                }
                makearef(arFromBox, loc.(sTemp).items);
                for(i=0; i<GetAttributesNum(arFromBox); i++)
                {
                    curItem = GetAttributeN(arFromBox, i);
                    attr = GetAttributeName(curItem);
                    if (attr != "")
                    {
                        if (!CheckAttribute(locTo, "box1.items." + attr))
                        {
                            locTo.box1.items.(attr) = 0;
                        }
                        locTo.box1.items.(attr) = makeint(sti(locTo.box1.items.(attr)) + makeint(GetAttributeValue(curItem)));
                    }
                }
                // del
        		DeleteAttribute(loc, sTemp + ".items");
        	    loc.(sTemp).items = "";
        	    loc.(sTemp) = Items_MakeTime(0, 0, 1, 2003);
        	    loc.(sTemp).money = 0;
            }
        }
        Pchar.SystemInfo.CabinType = newCab;
        n = FindLocation("My_Deck");
        if (n != -1)
        {
            if (sti(rShip.Class) > 4)
            {
                Locations[n].reload.l1.go = Pchar.SystemInfo.CabinType;
                Locations[n].reload.l1.emerge = "reload1";
            }
            else
            {
                Locations[n].reload.l1.go = "My_Deck_Medium";
                Locations[n].reload.l1.emerge = "reload_hold";
            }
        }
        n = FindLocation(Pchar.SystemInfo.CabinType);
        if (n != -1)
        {
            if (sti(rShip.Class) > 4)
            {
                Locations[n].reload.l1.go = "My_Deck";
                Locations[n].reload.l1.emerge = "reload1";
            }
            else
            {
                Locations[n].reload.l1.go = "My_Deck_Medium";
                Locations[n].reload.l1.emerge = "reload_cabin";
            }
        }
        n = FindLocation("My_Deck_Medium");
        if (n != -1)
        {
            Locations[n].reload.l1.go = Pchar.SystemInfo.CabinType;
        }
    }
}
// есть ли патент
bool isMainCharacterPatented()
{
    if(CheckAttribute(pchar, "EquipedPatentId") && CheckCharacterItem(pchar, Items[sti(pchar.EquipedPatentId)].id))
    {
        return true;
    }
    return false;
}

int GetPatentNation()
{
    if(CheckAttribute(pchar, "EquipedPatentId") && CheckCharacterItem(pchar, Items[sti(pchar.EquipedPatentId)].id))
    {
        return sti(Items[sti(pchar.EquipedPatentId)].Nation);
    }
    return -1;
}

// звания
void AddTitleNextRate(int nation, float num)
{
    if (isMainCharacterPatented() && sti(Items[sti(pchar.EquipedPatentId)].Nation) == nation)
    {
        Items[sti(pchar.EquipedPatentId)].TitulCurNext = stf(Items[sti(pchar.EquipedPatentId)].TitulCurNext) + num;
        if (stf(Items[sti(pchar.EquipedPatentId)].TitulCurNext) < 0) Items[sti(pchar.EquipedPatentId)].TitulCurNext = 0;
        if (stf(Items[sti(pchar.EquipedPatentId)].TitulCurNext) > MAX_TITLENEXTRATE) Items[sti(pchar.EquipedPatentId)].TitulCurNext = MAX_TITLENEXTRATE;
        Log_TestInfo("TitleCurNext = " + stf(Items[sti(pchar.EquipedPatentId)].TitulCurNext));
    }
}
// присвоить следующее?
bool isReadyToNextTitle(int nation)
{
    bool    ret = false;

    if (isMainCharacterPatented() && sti(Items[sti(pchar.EquipedPatentId)].Nation) == nation)
    {
        if (sti(Items[sti(pchar.EquipedPatentId)].TitulCur) < MAX_TITLE && (stf(Items[sti(pchar.EquipedPatentId)].TitulCurNext) / sti(Items[sti(pchar.EquipedPatentId)].TitulCur)) >= 3)
        {
            ret = true;
        }
    }

    return ret;
}
// проверка на допустимость игры в карты и кости -->
float GetCardsGameCheckRate()
{
	float k;
	float   fWin, fLose;

	fWin  = makefloat(Statistic_AddValue(Pchar, "GameCards_Win", 0));
    fLose = makefloat(Statistic_AddValue(Pchar, "GameCards_Lose", 0));
    if (fLose < 1) fLose = 1.0;

    k = fWin / fLose;

	return k;
}
bool CheckCardsGameSmallRate()
{
	bool    ret = true;

    if (GetCardsGameCheckRate() >= 15)
    {
        ret = false;
    }
	return ret;
}

bool CheckCardsGameBigRate()
{
	bool    ret = true;

    if (GetCardsGameCheckRate() >= 7)
    {
        ret = false;
    }
	return ret;
}

float GetDiceGameCheckRate()
{
	float k;
	float   fWin, fLose;

	fWin  = makefloat(Statistic_AddValue(Pchar, "GameDice_Win", 0));
    fLose = makefloat(Statistic_AddValue(Pchar, "GameDice_Lose", 0));
    if (fLose < 1) fLose = 1.0;

    k = fWin / fLose;

	return k;
}
bool CheckDiceGameSmallRate()
{
	bool    ret = true;

    if (GetDiceGameCheckRate() >= 15)
    {
        ret = false;
    }
	return ret;
}

bool CheckDiceGameBigRate()
{
	bool    ret = true;

    if (GetDiceGameCheckRate() >= 7)
    {
        ret = false;
    }
	return ret;
}
// проверка на допустимость игры в карты и кости <--
// boal 08.01.05 -->
int GetPartyCrewQuantity(ref _refCharacter, bool _removable) // true - если только наши
{
	int cn;
	int sumCrew = 0;
	ref officer;

	for(int i=0; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if (cn!=-1)
		{
            officer = GetCharacter(cn);
            if (!GetRemovable(officer) && _removable) continue; // только наши + ГГ
			sumCrew = sumCrew + GetCrewQuantity(officer);
		}
	}
	return sumCrew;
}

int GetTroopersCrewQuantity(ref _refCharacter)
{
	int cn, j;
	int compCrew;
	int sumCrew = 0;
	ref officer;

 	if (CheckOfficersPerk(_refCharacter, "Troopers"))
    {
        Log_TestInfo("-= GetTroopersCrewQuantit =-");
        for (j=1; j<COMPANION_MAX; j++) // ГГ отдельно
        {
	        cn = GetCompanionIndex(_refCharacter, j);
	        if (cn>0)
	        {
		        officer = GetCharacter(cn);
		        if (!GetRemovable(officer)) continue;

		        compCrew = GetCrewQuantity(officer) - GetMinCrewQuantity(officer);
		        if (compCrew < 0)
		        {
		           compCrew = 0;
		        }
				compCrew = GetWeaponCrew(officer, compCrew);  // без оружия просто не идут (как половина команды учет)

                if (compCrew > 0)
                {
	                RemoveCharacterGoodsSelf(officer, GOOD_WEAPON, makeint(compCrew/3 + 0.5));
	                SetCrewQuantity(officer, GetCrewQuantity(officer) - compCrew);
                	Log_SetStringToLog(GetConvertStrWithReplace("Variable_CharacterUtilite_11", "Logs.txt", "#space#", " ") + officer.Ship.Name + GetConvertStrWithReplace("Variable_CharacterUtilite_12", "Logs.txt", "#space#", " ") + compCrew + GetConvertStrWithReplace("Variable_CharacterUtilite_13", "Logs.txt", "#space#", " "));
                	AddCharacterExpToSkill(officer, "Defence", makeint(compCrew / 2 + 0.5)); //качаем защиту
                	AddCharacterExpToSkill(officer, "Grappling", makeint(compCrew / 2 + 0.5)); //качаем абордаж
                	sumCrew = sumCrew + compCrew;
                }
		    }
		}
    }
    // квестовый перк
    if (CheckAttribute(_refCharacter, "TempPerks.QuestTroopers"))
	{
        Log_TestInfo("-= QuestTroopers =-");
		for (j=1; j<COMPANION_MAX; j++) // ГГ отдельно
        {
	        cn = GetCompanionIndex(_refCharacter, j);
	        if (cn>0)
	        {
		        officer = GetCharacter(cn);
		        if (GetRemovable(officer)) continue; // токо квесты

		        compCrew = GetCrewQuantity(officer);
		        if (compCrew < 0)
		        {
		           compCrew = 0;
		        }
		        Log_SetStringToLog(GetConvertStrWithReplace("Variable_CharacterUtilite_14", "Logs.txt", "#space#", " ") + officer.Ship.Name + GetConvertStrWithReplace("Variable_CharacterUtilite_15", "Logs.txt", "#space#", " ") + compCrew + GetConvertStrWithReplace("Variable_CharacterUtilite_16", "Logs.txt", "#space#", " "));
                if (compCrew > 0)
                {
                	sumCrew = sumCrew + compCrew;
                }
		    }
		}
		DeleteAttribute(_refCharacter, "TempPerks.QuestTroopers");
	}
	return sumCrew;
}
// распределить перегруз экипажа по кораблям ГГ
void AddTroopersCrewToOther(ref _refCharacter)
{
	int cn, j;
	int compCrew;
	int sumCrew = 0;
	ref officer;

    compCrew = 0;
    if (GetMaxCrewQuantity(_refCharacter) < GetCrewQuantity(_refCharacter))
    {
        compCrew = GetCrewQuantity(_refCharacter) - GetMaxCrewQuantity(_refCharacter);
        SetCrewQuantity(_refCharacter, GetMaxCrewQuantity(_refCharacter));
    }
	if (compCrew > 0)
	{
	    for (j=1; j<COMPANION_MAX; j++) // ГГ отдельно
	    {
	        cn = GetCompanionIndex(_refCharacter, j);
	        if (cn>0)
	        {
		        officer = GetCharacter(cn);
		        if (!GetRemovable(officer)) continue;

                if (GetMaxCrewQuantity(officer) >= (GetCrewQuantity(officer) + compCrew))
                {
                    SetCrewQuantity(officer, (GetCrewQuantity(officer) + compCrew));
                    break;  // все влезли
                }
                else
                {
                    compCrew = (GetCrewQuantity(officer) + compCrew) - GetMaxCrewQuantity(officer);
                    SetCrewQuantity(officer, GetMaxCrewQuantity(officer));
                }
		    }
		}
	}
}
// boal 21.01.2004
int GetWeaponCrew(ref _char, int _crew)
{
    int weaponOnBoard = GetCargoGoods(_char, GOOD_WEAPON);
	if (_crew > weaponOnBoard)
	{
	    _crew = weaponOnBoard + makeint(( _crew - weaponOnBoard)/2.0 + 0.5);
	}
	return makeint(_crew);
}
// boal 08.01.05 <--

// ========================= eddy пока сюда перенесу
int GenerateNationTrade(int nation)
{
	int i = -1;
	// boal -->
	int   j = 0;
	bool  ok;

	while (i == -1 && j < 10)
	{
		i = rand(MAX_NATIONS - 1);
		ok = (GetNationRelation2MainCharacter(i) == RELATION_ENEMY) && (i != PIRATE); //fix 12.05.05
		if (ok || GetNationRelation(nation, i) == RELATION_ENEMY) // boal было nation == i || i == PIRATE- но сами себе можем!!!
		{
			i = -1;
		}
		j++;
	}
    // boal <--
	return i;
}

int RecalculateSquadronCargoLoad(ref _refCharacter)
{
	int i,cn;
	int retVal = RecalculateCargoLoad(_refCharacter);

	for(i=1; i<COMPANION_MAX; i++)
	{
		cn = GetCompanionIndex(_refCharacter,i);
		if(cn!=-1)
		{
			retVal = retVal + RecalculateCargoLoad(&Characters[cn]);
		}
	}
	return retVal;
}

// из Боф_реакшн
void LoansMoneyAvenger(ref _loan)
{
    Log_SetStringToLog(GetConvertStrWithReplace("Variable_CharacterUtilite_17", "Logs.txt", "#space#", " "));

    LoansMoneyAvengerAmount(_loan, 25);
}

void LoansMoneyAvengerAmount(ref _loan, int _sum)
{
    string typeHunter = NationShortName(sti(_loan.nation)) + "hunter";
    ChangeCharacterReputation(Pchar, -20);
    OfficersReaction("bad");
    if ( _loan.nation == PIRATE)
    {
        typeHunter = "enghunter";  // за пиратов мстит англия
    }
    ChangeCharacterHunterScore(PChar, typeHunter, _sum);
}
//homo возращает нпс стоящего на локаторе
int GetCharacterbyLocation(string location, string group, string locator)
{
    ref sld;
    for(int i=0;i<MAX_CHARACTERS;i++)
	{
        sld = &characters[i];
        if (sld.location == location && sld.location.group == group && sld.location.locator == locator) return i;
	}
	return -1;
}

// Warship -->
// Сделать ГГ мушкетером или обычным фехтовальщиком
bool SetMainCharacterToMushketer(string sMushket, bool _ToMushketer) // если _ToMushketer == true, значит делаем мушкетером, иначе - делаем ГГ фехтовальщиком
{
	int iItem;
	string sLastGun = "";

	if(_ToMushketer && sMushket != "") // Делаем ГГ мушкетером
	{
		iItem = GetItemIndex(sMushket);
		if(iItem == -1) return false;

		// Стоит проверка при надевании предмета. Если каким-то образом дошло до сюда, то тут не разрешим

		sLastGun = GetCharacterEquipByGroup(PChar, GUN_ITEM_TYPE);
		PChar.IsMushketer = true; // Ставим флаг "ГГ - мушкетер"
		PChar.IsMushketer.MushketID = sMushket; // Запомним, какой мушкет надели
		PChar.IsMushketer.LastGunID = sLastGun; // Запомним ID предыдущего пистоля
		PChar.model = PChar.model + "_mush";
		if (pchar.sex == "woman")
		{
			PChar.model.animation = "mushketer_whisper"; //отличий между анимациями нет, используем mushketer_whisper

		}
		else
		{
			PChar.model.animation = "mushketer"; // Сменим анимацию
		}
		Characters_RefreshModel(PChar); // Обновим модель. Важно: обновлять модель нужно ДО экипировки мушкетом
		EquipCharacterByItem(PChar, sMushket); // Экипируем мушкет
		PChar.Equip.TempGunID = sLastGun; // Пистоль оставляем экипированным, но в другой группе

	}
	else // Делаем ГГ обычным фехтовальщиком
	{
		PChar.model = FindStringBeforeChar(PChar.model, "_mush"); // Вернем модель и анимацию
		if (IsCharacterPerkOn(pchar,"AgileMan")) PChar.model.Animation = MainChAnim+"_fast";
		else PChar.model.Animation = MainChAnim;
		Characters_RefreshModel(PChar);
		RemoveCharacterEquip(PChar, GUN_ITEM_TYPE); // Снимим мушкет
		if(PChar.IsMushketer.LastGunID != "" && GetCharacterItem(PChar, PChar.IsMushketer.LastGunID) > 0)
		{
			EquipCharacterByItem(PChar, PChar.IsMushketer.LastGunID); // Оденем прошлый пистоль
		}

		DeleteAttribute(PChar, "IsMushketer");
		DeleteAttribute(PChar, "Equip.TempGunID");
	}

	return true;
}

// Можно-ли экипировать мушкет в локации?
bool CanEquipMushketOnLocation(string LocationID)
{
	int iLocation = FindLocation(LocationID);
	if(iLocation == -1) return false;

	if(HasSubStr(LocationID, "Tavern")) // В таверне нельзя
	{
		return false;
	}

	return true;
}

// Есть ли для нашего ГГ мушкетерская модель?
bool IsCharHaveMushketerModel(ref Character)
{
	String sModel = Character.Model;

	if(HasSubStr(sModel, "Blad") ||
	HasSubStr(sModel, "Whisper") ||
	HasSubStr(sModel, "PGG_Barhard") ||
	HasSubStr(sModel, "PGG_Anamaria") ||
	HasSubStr(sModel, "PGG_Victori") ||
	HasSubStr(sModel, "PGG_Angellica") ||
	HasSubStr(sModel, "Angelica") ||
	HasSubStr(sModel, "PGG_Beatric") ||
	HasSubStr(sModel, "PGG_Isabella") ||
	HasSubStr(sModel, "PGG_Cirilla") ||
	HasSubStr(sModel, "PGG_Isabella") ||
	HasSubStr(sModel, "PGG_Mary") ||
	HasSubStr(sModel, "PGG_Rumba") ||
	HasSubStr(sModel, "YokoDias") ||
	HasSubStr(sModel, "PGG_PettY") ||
	HasSubStr(sModel, "PGG_Shicoba") ||
	HasSubStr(sModel, "PGG_Black") ||
	HasSubStr(sModel, "PGG_Benito") ||
	HasSubStr(sModel, "PGG_Sharp") ||
	HasSubStr(sModel, "PGG_PeBlad") ||
	HasSubStr(sModel, "PGG_Montoia") ||
	HasSubStr(sModel, "Pat") ||
	HasSubStr(sModel, "Resc") ||
	HasSubStr(sModel, "Port") ||
	HasSubStr(sModel, "PGG_ShMor") ||
	HasSubStr(sModel, "PGG_ShBerg") ||
	HasSubStr(sModel, "PGG_Devlin") ||
	HasSubStr(sModel, "PGG_Uof") ||
	HasSubStr(sModel, "PGG_Alonso") ||
	HasSubStr(sModel, "PGG_Archy") ||
	HasSubStr(sModel, "PGG_Chard") ||
	HasSubStr(sModel, "PGG_Isterling") ||
	HasSubStr(sModel, "PGG_Barrows") ||
	HasSubStr(sModel, "PGG_Pitt") ||
	HasSubStr(sModel, "PGG_Claude_Durand") ||
	HasSubStr(sModel, "PGG_DeLuck") ||
	HasSubStr(sModel, "PGG_Fox") ||
	HasSubStr(sModel, "PGG_Hugh") ||
	HasSubStr(sModel, "PGG_Alex_blade") ||
	HasSubStr(sModel, "PGG_HuanChahotka") ||
	HasSubStr(sModel, "PGG_Doggerty") ||
	HasSubStr(sModel, "PGG_Fleetwood") ||
	HasSubStr(sModel, "PGG_Longway") ||
	HasSubStr(sModel, "PGG_Black") ||
	HasSubStr(sModel, "PGG_Yohang") ||
	HasSubStr(sModel, "PGG_Tich") ||
	HasSubStr(sModel, "PGG_Tibo") ||
	HasSubStr(sModel, "PGG_Hero") ||
	HasSubStr(sModel, "PGG_Blad_vorob") ||
	HasSubStr(sModel, "PGG_Ballantre") ||
	HasSubStr(sModel, "PGG_Dartanian") ||
	HasSubStr(sModel, "PGG_Enrique") ||
	HasSubStr(sModel, "PGG_Espinosa") ||
	HasSubStr(sModel, "PGG_Espinosa") ||
	HasSubStr(sModel, "PGG_Skeletcap") ||
	HasSubStr(sModel, "PGG_Skeletman") ||
	HasSubStr(sModel, "PGG_Baltrop") ||
	HasSubStr(sModel, "PGG_Nord") ||
	HasSubStr(sModel, "PGG_Lejitos") ||
	HasSubStr(sModel, "PGG_Vincento") ||
	HasSubStr(sModel, "PGG_Alvares") ||
	HasSubStr(sModel, "PGG_Natan") ||
	HasSubStr(sModel, "PGG_Darkhuman") ||
	HasSubStr(sModel, "PGG_Norman") ||
	HasSubStr(sModel, "PGG_Barbossa") ||
	HasSubStr(sModel, "PGG_Meriman") ||
	HasSubStr(sModel, "PGG_WillTerner") ||
	HasSubStr(sModel, "PGG_Kneepel") ||
	HasSubStr(sModel, "PGG_Rozencraft") ||
	HasSubStr(sModel, "Tichingitu"))
	{
		return true;
	}

	return false;
}

// Создадим клона персонажа. Корабль не копируется
int CreateCharacterClone(ref Character, int iLifeDay)
{
	int iTemp = NPC_GeneratePhantomCharacter("citizen", sti(Character.Nation), MAN, iLifeDay);
	if(iTemp != -1)
	{
		ref rCloneChar = &Characters[iTemp];
		ChangeAttributesFromCharacter(rCloneChar, Character, true);
	}

	return iTemp;
}

// Получим ID надетой одежды
String GetCharacterEquipSuitID(ref rChar)
{
	ref rItem;
	String sItem = GetCharacterEquipByGroup(rChar, SUIT_ITEM_TYPE);

	if(sItem == "") return INVALID_SUIT;

	rItem = ItemsFromID(sItem);

	if(sti(GetAttrValue(rItem, "Clothes"))) // Одежда
	{
		return sItem;
	}

	return INVALID_SUIT;
}
// <-- Warship
// --> ugeen   16.02.09
// Запомним офицеров во временном хранилище(нужно по Аскольду)
bool StoreOfficers_Ascold(ref refCh)
{
	if( CheckAttribute( refCh, "Fellows.Old") ) DeleteAttribute( refCh, "Fellows.Old" );

	string sTmp;
	aref arTmp;
	int i, idx;
	// сохраним офицеров
	makearef( arTmp, refCh.Fellows.Old.Officers );
	for(i = 1; i <= MAX_NUM_FIGHTERS; i++ )
	{
		idx = GetOfficersIndex(refCh,i);
		if( idx == -1 ) continue;
		sTmp = "id"+i;
		arTmp.(sTmp) = idx;
	}
	return true;
}

// Восстановить запомненных ранее офицеров
bool RestoreOfficers_Ascold(ref refCh)
{
	if( !CheckAttribute( refCh, "Fellows.Old") ) return false;

	int i,idx;
	aref arTmp,arCur;

	// Восстановление офицеров
	bAscoldForceRestore = 1; // LEO: вернуть ВСЕХ абордажников, в т.ч. раненых-совместителей
	makearef(arTmp, refCh.Fellows.Old.Officers);
	for(i=0; i<GetAttributesNum(arTmp); i++)
	{
		arCur = GetAttributeN(arTmp,i);
		idx = sti(GetAttributeValue(arCur));
		if( idx == -1 ) continue;
		SetOfficersIndex( refCh, -1 , idx );
	}

	// удаление временного хранилища офицеров
	bAscoldForceRestore = 0;
	DeleteAttribute(refCh,"Fellows.Old");
	return true;
}

void EquipCharacterByAtlas(ref chref)
{
	string groupID = MAPS_ITEM_TYPE;
	ref rLoc = ItemsFromID("MapsAtlas");
	chref.equip.(groupID) = rLoc.id;
}

// проверим наличие атласа и карты в нём
bool CheckMapForEquipped(ref refCh, string itemID)
{
	int   idLngFile;
	ref   arItem;

	arItem = ItemsFromID(itemID);
	idLngFile = LanguageOpenFile("ItemsDescribe.txt");

	if(sti(refCh.index) == GetMainCharacterIndex() && CheckCharacterItem(refCh, arItem.id))
	{
		if(!CheckCharacterItem(refCh, "MapsAtlas")) { // тривиальная проверка на наличие атласа - если его нет,  то получите и распишитесь
			GiveItem2Character(refCh, "MapsAtlas");
			EquipCharacterByAtlas(refCh);
		}
		if(!IsEquipCharacterByMap(refCh, itemID)) { // проверяем, экипирован ли ГГ  этой картой
			EquipCharacterByItem(refCh, itemID);
			Log_SetStringToLog(LanguageConvertString(idLngFile, arItem.name) +GetConvertStrWithReplace("Variable_CharacterUtilite_18", "Logs.txt", "#space#", " "));
			arItem = ItemsFromID("MapsAtlas");
			arItem.Weight = GetEquippedItemsWeight(refCh, MAPS_ITEM_TYPE);
		}
		else return false;
	}

	LanguageCloseFile(idLngFile);
	return true;
}

// проверка - есть ли новые карты для включения в атлас
void RefreshEquippedMaps(ref chref)
{
	int 	i;
	string  itemID, groupID;
    ref     itm;

	for (i=0; i<ITEMS_QUANTITY; i++)
	{
		makeref(itm,Items[i]);
		if(CheckAttribute(itm, "ID") && CheckAttribute(itm, "groupID"))
		{
			itemID = itm.id;
			groupID = itm.groupID;
			if(groupID == MAPS_ITEM_TYPE && !CheckAttribute(itm, "mapSpecial"))
			{
				CheckMapForEquipped(chref, itemID);
			}
		}
	}
}

void StoreEquippedMaps(ref refCh)
{
    aref arItems;
	string  sName, groupID;
	ref rLoc;

	if( CheckAttribute( refCh, "Stored.Maps") ) DeleteAttribute( refCh, "Stored.Maps" );
	makearef(arItems, refCh.items);
    int	Qty = GetAttributesNum(arItems);

	for (int a = 0; a < Qty; a++)
    {
        sName = GetAttributeName(GetAttributeN(arItems, a));
		rLoc = ItemsFromID(sName);
		if(CheckAttribute(rLoc, "GroupID"))
		{
			groupID = rLoc.groupID;
			if(groupID == MAPS_ITEM_TYPE)
			{
				if(IsEquipCharacterByMap(refCh, rLoc.id))
				// проверяем, экипирован ли ГГ  этой картой
				{
					refCh.Stored.Maps.(sName) = refCh.items.(sName);
				}
			}
		}
    }
}

void RestoreEquippedMaps(ref refCh)
{
    aref arItems;
	string sName;

	if( !CheckAttribute( refCh, "Stored.Maps") ) return;

	makearef(arItems, refCh.Stored.Maps);
    int Qty = GetAttributesNum(arItems);
    for (int a = 0; a < Qty; a++)
    {
        sName = GetAttributeName(GetAttributeN(arItems, a));
		TakeNItems(refCh, sName, 1);
    }
	DeleteAttribute(refCh, "Stored.Maps");
	RefreshEquippedMaps(refCh);
}
// <-- ugeen

void OfficersHold()
{
	int idx;
	for(int i=1; i<=MAX_NUM_FIGHTERS; i++)
	{
		idx = GetOfficersIndex(PChar,i);
		if (idx != -1) {
			ref offchar = GetCharacter(idx)
			SetCharacterTask_Stay(offchar);
		}
	}
	DeleteAttribute(pchar, "OfficersFreeMode"); // LEO: офицеры НЕ "вольно" (стоять) - авто-"в атаку" по алярму не сработает
}

void OfficersFollow()
{
	int idx;
	for(int i=1; i<=MAX_NUM_FIGHTERS; i++)
	{
		idx = GetOfficersIndex(PChar,i);
		if (idx != -1) {
			ref offchar = GetCharacter(idx)
			LAi_tmpl_SetFollow(offchar, GetMainCharacter(), -1.0);
		}
	}
	DeleteAttribute(pchar, "OfficersFreeMode"); // LEO: офицеры "за мной"/"в атаку" - снимаем метку "вольно"
}

void OfficersFree()
{
    int idx;
    for(int i=1; i<=MAX_NUM_FIGHTERS; i++)
    {
        idx = GetOfficersIndex(PChar,i);
        if (idx != -1)
        {
            ref offchar = GetCharacter(idx);
            if(bAbordageStarted) SetCharacterTask_GotoPoint(offchar, "rld", LAi_FindFreeRandomLocator("rld"));
            else LAi_tmpl_walk_InitTemplate(offchar);
        }
    }
    pchar.OfficersFreeMode = true; // LEO: офицеры "вольно" - при алярме на суше авто-переключим "в атаку" (LAi_group_UpdateAlarm)
}

//Boyer mod #20170318-25 for applying item equip logic after an officer receives new perk
void CharacterCheckEquipAll(ref refCharacter)
{

	if(!CheckAttribute(refCharacter, "id")) return;
	//The following is derived from itemstrade.c and itemsbox.c
	//Calls functions in CharacterUtilite.c to apply logic to equip item from refCharacter's inventory
	if (CheckAttribute(refCharacter, "skill.Fencing")) {
		EquipCharacterByItem(refCharacter, FindCharacterItemByGroup(refCharacter,BLADE_ITEM_TYPE));
		if (GetCharacterSkill(refCharacter,"Fencing") > 0.1) {
            EquipCharacterByItem(refCharacter, FindCharacterItemByGroup(refCharacter,CIRASS_ITEM_TYPE));
		}
	}
	if (CheckAttribute(refCharacter, "skill.Pistol") && GetCharacterSkill(refCharacter,"Pistol") > 0.1 )
	{
		EquipCharacterByItem(refCharacter, FindCharacterItemByGroup(refCharacter,GUN_ITEM_TYPE));
	}
}

// dolphin смена мушкета
#event_handler("Event_SwapWeapon", "SwapWeapon");
void SwapWeapon()
{
	SetMainCharacterToMushketer(pchar.mushket, true);
	PostEvent("Event_SwapWeapon2", 100);
}

#event_handler("Event_SwapWeapon3", "SwapWeapon3");
void SwapWeapon3()
{
	SetMainCharacterToMushketer(pchar.mushket, false);
	PostEvent("Event_SwapWeapon2", 100);
}

#event_handler("Event_SwapWeapon2", "SwapWeaponFight");
void SwapWeaponFight()
{
	LAi_SetPlayerType(pchar);
	LAi_SetFightMode(pchar, true);
	PostEvent("Event_SwapWeapon4", 2000);
}

#event_handler("Event_SwapWeapon4", "SwapWeaponFight2");
void SwapWeaponFight2()
{
	pchar.mushket.timer = false;
}

#event_handler("Lilarcor_Talks", "Lilarcor_Talks");
void Lilarcor_Talks()
{
	switch (pchar.equip.blade)
	{
		case "Lilarcor_Sword1": LAi_CharacterPlaySound(PChar, "Lilarcor_Bers_Sword1"); break;
		case "Lilarcor_Sword2": LAi_CharacterPlaySound(PChar, "Lilarcor_Bers_Sword2"); break;
		case "Lilarcor_Sword3": LAi_CharacterPlaySound(PChar, "Lilarcor_Bers_Sword3"); break;
	}
	ActivateCharacterPerk(pchar, "Rush");
	pchar.perks.list.Rush.active = 3600;
	pchar.perks.list.Rush.delay = 3600;
	pchar.chr_ai.energy = pchar.chr_ai.energyMax;
	log_info(GetConvertStrWithReplace("Variable_CharacterUtilite_19", "Logs.txt", "#space#", " "));
}

#event_handler("Lilarcor_Talks2", "Lilarcor_Talks2");
void Lilarcor_Talks2()
{
	LAi_CharacterPlaySound(PChar, "Lilarcor_rnd");
}

void RepairMasts(ref _Char)
{
	DeleteAttribute(_Char,"ship.masts");

	ref realShip;
	int shipType = sti(_Char.Ship.Type);
	if(shipType != SHIP_NOTUSED) realShip = GetRealShip(shipType); else return;

	DeleteAttribute(realShip,"mastHP");
	DeleteAttribute(realShip,"mastHPrep");
}

int GetCharacterItemWithCabin(ref _refCharacter,string itemName,bool ignore)
{
	int qty = 0;
	string sItemAttr = "Items."+itemName; // Gregg: одна склейка на вызов вместо трёх
	if(CheckAttribute(_refCharacter,sItemAttr))	qty = qty + sti(_refCharacter.Items.(itemName));
	string sCabin = Get_My_Cabin();
	if (!ignore && loadedLocation.id != sCabin) return qty;
	aref chests;
	if (sCabin == "") return qty;
	// Gregg: локация каюты ищется один раз, а не 2+N раз на вызов (FindLocation стоял в двух проверках и ещё в теле цикла)
	int locN = FindLocation(sCabin);
	if (locN < 0) return qty; // Gregg: гард — иначе ниже уходило в locations[-1]
	if (!CheckAttribute(locations[locN],"box1")) return qty;
	int chestsnum = CheckCabinBoxes(locations[locN]);
	for(int i = 1; i <= chestsnum; i++)
	{
		string boo = "box"+i;
		makearef(chests,locations[locN].(boo));
		if(CheckAttribute(chests,sItemAttr))
		{
			qty = qty + sti(chests.Items.(itemName));
		}
	}
	return qty;
}

void TakeNItemsWithCabin(ref _refCharacter,string itemName,int quant, bool onlycabin)
{
	int qty = quant;
	string sItemAttr = "Items."+itemName; // Gregg: одна склейка на вызов
	if(!onlycabin && CheckAttribute(_refCharacter,sItemAttr) && sti(_refCharacter.Items.(itemName)) != 0)
	{
		if (sti(_refCharacter.Items.(itemName)) >= -qty) 
		{
			TakeNItems(_refCharacter,itemName,qty);
			return;
		}
		else 
		{
			qty += sti(_refCharacter.Items.(itemName));
			TakeNItems(_refCharacter,itemName,-sti(_refCharacter.Items.(itemName)));
			
			
		}
	}
	aref chests;
	// Gregg: гард + один поиск локации на вызов. Было locations[FindLocation(Get_My_Cabin())] без проверок,
	// т.е. locations[-1] при пустом или ненайденном CabinType, и ещё раз FindLocation в теле цикла.
	string sCabin = Get_My_Cabin();
	if (sCabin == "") return;
	int locN = FindLocation(sCabin);
	if (locN < 0) return;
	int chestsnum = CheckCabinBoxes(locations[locN]);
	for(int i = 1; i <= chestsnum; i++)
	{
		string boo = "box"+i;
		makearef(chests,locations[locN].(boo));
		if(CheckAttribute(chests,sItemAttr) && sti(chests.Items.(itemName)) != 0)
		{
			if (sti(chests.Items.(itemName)) >= -qty)
			{
				TakeNItems(chests,itemName,qty);
				return;
			}
			else 
			{
				qty += sti(chests.Items.(itemName));
				TakeNItems(chests,itemName,-sti(chests.Items.(itemName)));
			}
		}
	}
}

int CheckCabinBoxes(ref loca)
{
	int qty = 0;
	for(int i = 1; i <= 4; i++)
	{
		if (CheckAttribute(loca,"box"+i)) qty++;
	}
	return qty;
}

// Gregg: снять до iNum штук ТОЛЬКО из сундуков каюты. Возвращает РЕАЛЬНО снятое количество.
// Существует потому, что TakeNItemsWithCabin ничего не возвращает и при нехватке молча недодаёт —
// вызывающий не мог узнать реальное число и выдавал запрошенное, из-за чего предметы плодились/пропадали.
// Тот же приём, что LEO применил в Fence_TakeIngots (scripts\utils.c) и ровно по той же причине.
int TakeItemsFromCabinChests(string itemName, int iNum)
{
	if (iNum <= 0) return 0;
	string sCabin = Get_My_Cabin();
	if (sCabin == "") return 0;
	int locN = FindLocation(sCabin);
	if (locN < 0) return 0;

	string sItemAttr = "Items." + itemName;
	int got = 0;
	int n, inChest;
	aref chests;
	int chestsnum = CheckCabinBoxes(locations[locN]);
	for (int i = 1; i <= chestsnum; i++)
	{
		if (got >= iNum) break;
		string boo = "box" + i;
		makearef(chests, locations[locN].(boo));
		inChest = 0;
		if (CheckAttribute(chests, sItemAttr)) inChest = sti(chests.Items.(itemName));
		if (inChest > 0)
		{
			n = inChest;
			if (n > iNum - got) n = iNum - got;
			TakeNItems(chests, itemName, -n);
			got = got + n;
		}
	}
	return got;
}

// Gregg: снять до iNum штук с держателя (персонаж либо сундук). Возвращает РЕАЛЬНО снятое.
int TakeItemsFromHolder(ref holder, string itemName, int iNum)
{
	if (iNum <= 0) return 0;
	int have = GetCharacterItem(holder, itemName);
	if (have <= 0) return 0;
	int n = have;
	if (n > iNum) n = iNum;
	TakeNItems(holder, itemName, -n);
	return n;
}

void AutoequipFromCabin(ref chr)
{
	int 	i;
	float	freeWeight, fItemWeight;

	string sTemp = "";

	freeWeight = GetMaxItemsWeight(chr) - GetItemsWeight(chr);
	if (freeWeight < 0.1)
	{
		// Gregg: строка про пол нужна только этому логу — незачем тянуть её на каждого офицера
		if (CheckAttribute(chr,"sex") && chr.sex == "woman") sTemp = GetConvertStrWithReplace("Variable_itemstrade_22", "Interface.txt", "#space#", " ");
		Log_Info(GetFullName(chr) + GetConvertStrWithReplace("Variable_itemstrade_23", "Interface.txt", "#space#", " ") + sTemp + GetConvertStrWithReplace("Variable_itemstrade_24", "Interface.txt", "#space#", " "));
		return;
	}

	// Gregg: нет списка закупок — дальше делать нечего, выходим до открытия файла строк и до цикла.
	// СТРОГО ниже проверки веса: лог про перегруз печатается и без списка, и его видит игрок (экранный лог + журнал).
	if (!CheckAttribute(chr, "TransferItems.I")) return;

	int idLngFile = LanguageOpenFile("ItemsDescribe.txt");
	// Gregg: строки лога инвариантны — было по два GetConvertStrWithReplace на КАЖДЫЙ перенесённый предмет
	string sLogTook = GetConvertStrWithReplace("Variable_itemstrade_50", "Interface.txt", "#space#", " ");
	string sLogUnits = GetConvertStrWithReplace("Variable_itemstrade_27", "Interface.txt", "#space#", " ");

	aref arInventory, arItem;
	string sItem;
	ref rItem;

	makearef(arInventory, chr.TransferItems.I);
	int nItems = GetAttributesNum(arInventory); // Gregg: список закупок внутри цикла не меняется — не пересчитывать на каждой итерации
	for (i = 0; i < nItems; i++)
	{
		arItem = GetAttributeN(arInventory, i);
		sItem = GetAttributeName(arItem);
		rItem = ItemsFromID(sItem);

		if (IsGenerableItem(sItem)) continue;
		if (!CheckAttribute(rItem, "sortIndex"))
		{
			if (!HasSubStr(sItem, "CompCraft")) continue;//в списке только расходники
		}
		else
		{
			if (rItem.SortIndex == 1 || rItem.SortIndex == 2); else continue;//в списке расходники и крафт
		}
		if (rItem.ItemType == "CRAFTCOMPONENTS") continue;

		if (sItem == "Lockpick") continue;//отмычки пропускаем
		if (sItem == "CompCraft_Tools" || sItem == "CompCraft_Locksmith" || sItem == "CompCraft_Puleleyka") continue; //исключение выбранных Шахом штук
		int want, have, need, fit, took;
		want = sti(arInventory.(sItem));   // сколько всего должно быть у офицера по списку
		have = GetCharacterItem(chr, sItem);
		need = want - have;
		if (need <= 0) continue; // этого припаса уже достаточно

		// Gregg: у предмета без атрибута weight GetItemWeight отдаёт 0 — без этой проверки тут было деление на ноль
		fItemWeight = GetItemWeight(sItem);
		if (fItemWeight > 0.0)
		{
			fit = makeint(freeWeight / fItemWeight);
			if (need > fit) need = fit;
		}
		if (need <= 0) continue; // не влезет даже одна штука

		// Gregg: СНАЧАЛА снимаем из источника и узнаём РЕАЛЬНО снятое, и лишь потом выдаём ровно его.
		// Раньше снималось rq, а выдавалось qty — две разные формулы, которые расходились:
		//   rq считался ДО весового клампа и после него не пересчитывался -> каюта отдавала 10, офицер получал 3 (пропажа);
		//   curTraderQty учитывал СВОИ предметы офицера как доступные в каюте -> снять просили больше, чем там лежит (дюп).
		// Теперь рассинхрон невозможен структурно: сколько снято — столько и выдано.
		took = TakeItemsFromCabinChests(sItem, need);
		if (took <= 0) continue; // в источнике пусто

		TakeNItems(chr, sItem, took);

		Log_Info(GetFullName(chr) + " " + sLogTook + "'" + LanguageConvertString(idLngFile, rItem.name) + "' " + took + sLogUnits);
		freeWeight -= fItemWeight*took;
	}

	LanguageCloseFile(idLngFile);
}

void AutoequipFromChest(ref chr, ref chr1)
{
	int 	i;
	float	freeWeight, fItemWeight;

	string sTemp = "";

	freeWeight = GetMaxItemsWeight(chr) - GetItemsWeight(chr);
	if (freeWeight < 0.1)
	{
		// Gregg: строка про пол нужна только этому логу — незачем тянуть её на каждого офицера
		if (CheckAttribute(chr,"sex") && chr.sex == "woman") sTemp = GetConvertStrWithReplace("Variable_itemstrade_22", "Interface.txt", "#space#", " ");
		Log_Info(GetFullName(chr) + GetConvertStrWithReplace("Variable_itemstrade_23", "Interface.txt", "#space#", " ") + sTemp + GetConvertStrWithReplace("Variable_itemstrade_24", "Interface.txt", "#space#", " "));
		return;
	}

	// Gregg: нет списка закупок — дальше делать нечего, выходим до открытия файла строк и до цикла.
	// СТРОГО ниже проверки веса: лог про перегруз печатается и без списка, и его видит игрок (экранный лог + журнал).
	if (!CheckAttribute(chr, "TransferItems.I")) return;

	int idLngFile = LanguageOpenFile("ItemsDescribe.txt");
	// Gregg: строки лога инвариантны — было по два GetConvertStrWithReplace на КАЖДЫЙ перенесённый предмет
	string sLogTook = GetConvertStrWithReplace("Variable_itemstrade_51", "Interface.txt", "#space#", " ");
	string sLogUnits = GetConvertStrWithReplace("Variable_itemstrade_27", "Interface.txt", "#space#", " ");

	aref arInventory, arItem;
	string sItem;
	ref rItem;

	makearef(arInventory, chr.TransferItems.I);
	int nItems = GetAttributesNum(arInventory); // Gregg: список закупок внутри цикла не меняется — не пересчитывать на каждой итерации
	for (i = 0; i < nItems; i++)
	{
		arItem = GetAttributeN(arInventory, i);
		sItem = GetAttributeName(arItem);
		rItem = ItemsFromID(sItem);

		if (IsGenerableItem(sItem)) continue;
		if (!CheckAttribute(rItem, "sortIndex"))
		{
			if (!HasSubStr(sItem, "CompCraft")) continue;//в списке только расходники
		}
		else
		{
			if (rItem.SortIndex == 1 || rItem.SortIndex == 2); else continue;//в списке расходники и крафт
		}
		if (rItem.ItemType == "CRAFTCOMPONENTS") continue;

		if (sItem == "Lockpick") continue;//отмычки пропускаем
		if (sItem == "CompCraft_Tools" || sItem == "CompCraft_Locksmith" || sItem == "CompCraft_Puleleyka") continue; //исключение выбранных Шахом штук
		int want, have, need, fit, took;
		want = sti(arInventory.(sItem));   // сколько всего должно быть у офицера по списку
		have = GetCharacterItem(chr, sItem);
		need = want - have;
		if (need <= 0) continue; // этого припаса уже достаточно

		// Gregg: у предмета без атрибута weight GetItemWeight отдаёт 0 — без этой проверки тут было деление на ноль
		fItemWeight = GetItemWeight(sItem);
		if (fItemWeight > 0.0)
		{
			fit = makeint(freeWeight / fItemWeight);
			if (need > fit) need = fit;
		}
		if (need <= 0) continue; // не влезет даже одна штука

		// Gregg: СНАЧАЛА снимаем и узнаём РЕАЛЬНО снятое, и лишь потом выдаём ровно его — не наоборот.
		// Раньше снималось rq, а выдавалось qty; формулы считались порознь и расходились:
		//   rq считался ДО весового клампа -> из сундука уходило больше, чем доходило до офицера (пропажа);
		//   гарда rq<=0 тут не было (в каютной копии он был) -> при rq<0 TakeNItems(chr1, sItem, -rq) ДОКЛАДЫВАЛ в сундук (дюп).
		// Теперь рассинхрон невозможен структурно: сколько снято — столько и выдано.
		took = TakeItemsFromHolder(chr1, sItem, need);
		if (took <= 0) continue; // в источнике пусто

		TakeNItems(chr, sItem, took);

		Log_Info(GetFullName(chr) + " " + sLogTook + "'" + LanguageConvertString(idLngFile, rItem.name) + "' " + took + sLogUnits);
		freeWeight -= fItemWeight*took;
	}

	LanguageCloseFile(idLngFile);
}
