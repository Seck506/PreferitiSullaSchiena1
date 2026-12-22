#include "Config.h"
#include "Placement.h"

#include <spdlog/sinks/basic_file_sink.h>

#include <array>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace
{
	namespace fs = std::filesystem;
	namespace logs = SKSE::log;

	using Clock = std::chrono::steady_clock;

	constexpr auto kIniPath = "Data/SKSE/Plugins/PreferitiSullaSchiena.ini"sv;

	enum Slot : std::size_t
	{
		kTwoHandedA,
		kTwoHandedB,
		kBow,
		kShield,
		kAmmo,
		kSlotCount
	};

	class Manager
	{
	public:
		static Manager& Get()
		{
			static Manager instance;
			return instance;
		}

		// Chiamabile da qualsiasi thread: il lavoro vero avviene in Update().
		void MarkDirty() { _dirty = true; }

		// Prima di caricare un salvataggio lo scheletro viene distrutto: stacchiamo tutto.
		void Reset()
		{
			for (auto& shown : _shown) {
				Remove(shown);
			}
			_dirty = true;
		}

		// Eseguito a ogni frame, nel thread principale.
		void Update(RE::PlayerCharacter* a_player)
		{
			const auto now = Clock::now();
			if (now >= _nextIniCheck) {
				_nextIniCheck = now + 1s;
				ReloadIniIfChanged();
			}

			const auto root = a_player->Get3D(false);
			if (!root) {
				return;
			}

			// Il gioco ricrea il corpo quando si cambia zona, razza ecc.
			if (root != _root || !StillAttached(root)) {
				_root = root;
				_dirty = true;
			}

			// Al momento dell'evento l'inventario può non essere ancora aggiornato:
			// ricontrolliamo una seconda volta poco dopo.
			if (_dirty.exchange(false)) {
				Refresh(a_player, root);
				_recheckAt = now + 300ms;
				_recheck = true;
			} else if (_recheck && now >= _recheckAt) {
				_recheck = false;
				Refresh(a_player, root);
			}
		}

	private:
		struct Shown
		{
			RE::TESBoundObject*       object{ nullptr };
			RE::NiPointer<RE::NiNode> node;
			bool                      pushedOut{ false };
		};

		struct Wanted
		{
			std::array<RE::TESBoundObject*, kSlotCount> slots{};
			bool                                        twoHandedOnBack{ false };
		};

		const SlotConfig& GetConfig(std::size_t a_slot) const
		{
			switch (a_slot) {
			case kTwoHandedA:
				return _config.twoHandedA;
			case kTwoHandedB:
				return _config.twoHandedB;
			case kBow:
				return _config.bow;
			case kShield:
				return _config.shield;
			default:
				return _config.ammo;
			}
		}

		void ReloadIniIfChanged()
		{
			std::error_code ec;
			const auto      time = fs::last_write_time(fs::path(kIniPath), ec);
			if (ec || time == _iniTime) {
				return;
			}
			std::ifstream file{ fs::path(kIniPath) };
			if (!file) {
				return;
			}
			_iniTime = time;
			_config = Config{};
			_config.Load(file);
			logs::info("configurazione caricata");

			for (auto& shown : _shown) {
				Remove(shown);
			}
			_dirty = true;
		}

		bool StillAttached(const RE::NiAVObject* a_root) const
		{
			for (const auto& shown : _shown) {
				if (!shown.node) {
					continue;
				}
				const RE::NiAVObject* it = shown.node.get();
				while (it && it != a_root) {
					it = it->parent;
				}
				if (!it) {
					return false;
				}
			}
			return true;
		}

		static bool IsTwoHanded(const RE::TESObjectWEAP* a_weapon)
		{
			return a_weapon->IsTwoHandedSword() || a_weapon->IsTwoHandedAxe();
		}

		static bool IsRelevant(RE::TESBoundObject& a_object)
		{
			if (const auto weapon = a_object.As<RE::TESObjectWEAP>()) {
				return IsTwoHanded(weapon) || weapon->IsBow() || weapon->IsCrossbow();
			}
			if (const auto armor = a_object.As<RE::TESObjectARMO>()) {
				return armor->HasPartOf(RE::BGSBipedObjectForm::BipedObjectSlot::kShield);
			}
			return a_object.As<RE::TESAmmo>() != nullptr;
		}

		// Quante copie sono tra i preferiti E non equipaggiate.
		static std::int32_t CountStowed(const RE::InventoryEntryData& a_entry)
		{
			std::int32_t count = 0;
			if (a_entry.extraLists) {
				for (const auto& extra : *a_entry.extraLists) {
					if (extra && extra->HasType<RE::ExtraHotkey>() &&
						!extra->HasType<RE::ExtraWorn>() && !extra->HasType<RE::ExtraWornLeft>()) {
						count += std::max<std::int32_t>(1, extra->GetCount());
					}
				}
			}
			return count;
		}

		static Wanted FindWanted(RE::PlayerCharacter* a_player)
		{
			Wanted                           wanted;
			std::vector<RE::TESBoundObject*> twoHanded;
			std::vector<RE::TESBoundObject*> bows;
			std::vector<RE::TESBoundObject*> shields;
			std::vector<RE::TESBoundObject*> ammo;

			const auto inventory = a_player->GetInventory(IsRelevant);
			for (const auto& [object, data] : inventory) {
				const auto& [total, entry] = data;
				if (!object || !entry || total <= 0) {
					continue;
				}
				const auto stowed = std::min(CountStowed(*entry), total);
				if (stowed <= 0) {
					continue;
				}
				if (const auto weapon = object->As<RE::TESObjectWEAP>()) {
					if (IsTwoHanded(weapon)) {
						twoHanded.insert(twoHanded.end(), static_cast<std::size_t>(std::min(stowed, 2)), object);
					} else {
						bows.push_back(object);
					}
				} else if (object->As<RE::TESObjectARMO>()) {
					shields.push_back(object);
				} else {
					ammo.push_back(object);
				}
			}

			// Ordine stabile, così gli oggetti non si scambiano di posto da soli.
			const auto sort = [](auto& a_list) {
				std::ranges::sort(a_list, {}, [](const auto* a_obj) { return a_obj->GetFormID(); });
			};
			sort(twoHanded);
			sort(bows);
			sort(shields);
			sort(ammo);

			const auto equipped = a_player->GetEquippedObject(false);
			const auto equippedWeapon = equipped ? equipped->As<RE::TESObjectWEAP>() : nullptr;
			if (equippedWeapon && IsTwoHanded(equippedWeapon)) {
				wanted.twoHandedOnBack = true;
				// Lo spadone equipaggiato occupa già la diagonale del gioco:
				// l'altro usa quella opposta e la X resta.
				if (!twoHanded.empty()) {
					wanted.slots[kTwoHandedB] = twoHanded[0];
				}
			} else {
				if (!twoHanded.empty()) {
					wanted.slots[kTwoHandedA] = twoHanded[0];
				}
				if (twoHanded.size() > 1) {
					wanted.slots[kTwoHandedB] = twoHanded[1];
				}
			}
			if (!bows.empty()) {
				wanted.slots[kBow] = bows[0];
			}
			if (!shields.empty()) {
				wanted.slots[kShield] = shields[0];
			}
			if (!ammo.empty()) {
				wanted.slots[kAmmo] = ammo[0];
			}
			return wanted;
		}

		void Refresh(RE::PlayerCharacter* a_player, RE::NiAVObject* a_root)
		{
			Wanted wanted;

			// Niente armi addosso a lupi mannari e signori dei vampiri.
			const auto race = a_player->GetRace();
			if (race && race->HasKeywordString("ActorTypeNPC"sv)) {
				wanted = FindWanted(a_player);
			}

			const bool twoHanded = wanted.twoHandedOnBack ||
			                       (wanted.slots[kTwoHandedA] && _config.twoHandedA.enabled) ||
			                       (wanted.slots[kTwoHandedB] && _config.twoHandedB.enabled);

			for (std::size_t i = 0; i < kSlotCount; ++i) {
				auto       config = GetConfig(i);
				const bool pushedOut = twoHanded && config.extraDistance != 0.0f;
				if (pushedOut) {
					config.pose.pos.y -= config.extraDistance;
				}
				auto&       shown = _shown[i];
				const auto  object = config.enabled ? wanted.slots[i] : nullptr;

				const bool attached = shown.node && IsUnder(shown.node.get(), a_root);
				if (shown.object == object && (!object || (attached && shown.pushedOut == pushedOut))) {
					continue;
				}
				Remove(shown);
				if (object) {
					Attach(shown, object, config, a_player, a_root);
					shown.pushedOut = pushedOut;
				}
			}
		}

		static bool IsUnder(const RE::NiAVObject* a_node, const RE::NiAVObject* a_root)
		{
			while (a_node && a_node != a_root) {
				a_node = a_node->parent;
			}
			return a_node != nullptr;
		}

		static void Remove(Shown& a_shown)
		{
			if (a_shown.node && a_shown.node->parent) {
				a_shown.node->parent->DetachChild(a_shown.node.get());
			}
			a_shown.node.reset();
			a_shown.object = nullptr;
		}

		static const char* GetModelPath(RE::TESBoundObject* a_object, RE::PlayerCharacter* a_player)
		{
			if (const auto weapon = a_object->As<RE::TESObjectWEAP>()) {
				return weapon->GetModel();
			}
			if (const auto ammo = a_object->As<RE::TESAmmo>()) {
				return ammo->GetModel();
			}
			if (const auto armor = a_object->As<RE::TESObjectARMO>()) {
				const auto base = a_player->GetActorBase();
				const auto sex = base && base->GetSex() == RE::SEX::kFemale ? 1u : 0u;
				for (const auto addon : armor->armorAddons) {
					if (!addon || !addon->IsValidRace(a_player->GetRace())) {
						continue;
					}
					for (const auto s : { sex, 0u }) {
						const auto path = addon->bipedModels[s].GetModel();
						if (path && *path) {
							return path;
						}
					}
				}
			}
			return nullptr;
		}

		static Placement::Vec3 GetCenter(RE::TESBoundObject* a_object, const RE::NiAVObject* a_model)
		{
			// Per gli scudi il modello indossato non è quello a cui si riferiscono i limiti del record.
			if (!a_object->Is(RE::FormType::Armor)) {
				const auto& lo = a_object->boundData.boundMin;
				const auto& hi = a_object->boundData.boundMax;
				if (hi.x > lo.x && hi.y > lo.y) {
					return { (lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f, 0.0f };
				}
			}
			const auto& bound = a_model->worldBound;
			if (bound.radius > 0.0f && bound.radius < 200.0f && bound.center.Length() < 100.0f) {
				return { bound.center.x, bound.center.y, 0.0f };
			}
			return {};
		}

		static void Attach(Shown& a_shown, RE::TESBoundObject* a_object, const SlotConfig& a_config,
			RE::PlayerCharacter* a_player, RE::NiAVObject* a_root)
		{
			a_shown.object = a_object;

			const auto path = GetModelPath(a_object, a_player);
			if (!path || !*path) {
				logs::warn("{:08X}: nessun modello", a_object->GetFormID());
				return;
			}

			const auto boneObject = a_root->GetObjectByName(a_config.bone);
			const auto bone = boneObject ? boneObject->AsNode() : nullptr;
			if (!bone) {
				logs::warn("osso '{}' non trovato", a_config.bone);
				return;
			}

			RE::NiPointer<RE::NiNode>               original;
			const RE::BSModelDB::DBTraits::ArgsType args{};
			const auto                              error = RE::BSModelDB::Demand(path, original, args);
			if (error != RE::BSResource::ErrorCode::kNone || !original) {
				logs::warn("modello non caricato: {}", path);
				return;
			}

			// L'originale è condiviso con tutto il gioco: lavoriamo solo su una copia.
			const RE::NiPointer<RE::NiObject> clone{ original->Clone() };
			const auto                        model = clone ? clone->AsNode() : nullptr;
			if (!model) {
				logs::warn("copia del modello non riuscita: {}", path);
				return;
			}

			Clean(model);
			model->name = "PreferitiSullaSchiena";
			model->local = RE::NiTransform{};
			RE::NiUpdateData update{};
			model->Update(update);

			const auto placed = Placement::Compute(a_config.pose, GetCenter(a_object, model));
			for (std::size_t r = 0; r < 3; ++r) {
				for (std::size_t c = 0; c < 3; ++c) {
					model->local.rotate.entry[r][c] = placed.rotate[r][c];
				}
			}
			model->local.translate = { placed.translate.x, placed.translate.y, placed.translate.z };
			model->local.scale = placed.scale;

			bone->AttachChild(model, true);
			model->Update(update);

			a_shown.node.reset(model);
			logs::info("{} ({:08X}) sulla schiena", a_object->GetName(), a_object->GetFormID());
		}

		static void Clean(RE::NiNode* a_model)
		{
			if (const auto fade = a_model->AsFadeNode()) {
				fade->GetRuntimeData().currentFade = 1.0f;
			}

			RE::BSVisit::TraverseScenegraphObjects(a_model, [](RE::NiAVObject* a_object) {
				// Senza collisioni: non deve urtare il personaggio.
				a_object->collisionObject.reset();

				// Strati di sangue, che il gioco accende solo in combattimento.
				if (const auto geometry = a_object->AsGeometry()) {
					const std::string_view name{ a_object->name.c_str() ? a_object->name.c_str() : "" };
					const auto             shader = geometry->GetGeometryRuntimeData().shaderProperty.get();
					if (name.contains("Blood"sv) ||
						(shader && shader->flags.any(RE::BSShaderProperty::EShaderPropertyFlag::kWeaponBlood))) {
						a_object->SetAppCulled(true);
					}
				}
				return RE::BSVisit::BSVisitControl::kContinue;
			});
		}

		Config                        _config;
		fs::file_time_type            _iniTime{};
		std::array<Shown, kSlotCount> _shown;
		RE::NiAVObject*               _root{ nullptr };  // solo per confronto, mai dereferenziato
		std::atomic_bool              _dirty{ true };
		bool                          _recheck{ false };
		Clock::time_point             _recheckAt{};
		Clock::time_point             _nextIniCheck{};
	};

	class Events :
		public RE::BSTEventSink<RE::TESEquipEvent>,
		public RE::BSTEventSink<RE::TESContainerChangedEvent>,
		public RE::BSTEventSink<RE::TESSwitchRaceCompleteEvent>,
		public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		static void Register()
		{
			static Events instance;
			if (const auto source = RE::ScriptEventSourceHolder::GetSingleton()) {
				source->AddEventSink<RE::TESEquipEvent>(&instance);
				source->AddEventSink<RE::TESContainerChangedEvent>(&instance);
				source->AddEventSink<RE::TESSwitchRaceCompleteEvent>(&instance);
			}
			if (const auto ui = RE::UI::GetSingleton()) {
				ui->AddEventSink<RE::MenuOpenCloseEvent>(&instance);
			}
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESEquipEvent* a_event, RE::BSTEventSource<RE::TESEquipEvent>*) override
		{
			if (a_event && a_event->actor && a_event->actor->IsPlayerRef()) {
				Manager::Get().MarkDirty();
			}
			return RE::BSEventNotifyControl::kContinue;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESContainerChangedEvent* a_event, RE::BSTEventSource<RE::TESContainerChangedEvent>*) override
		{
			constexpr RE::FormID kPlayer = 0x14;
			if (a_event && (a_event->oldContainer == kPlayer || a_event->newContainer == kPlayer)) {
				Manager::Get().MarkDirty();
			}
			return RE::BSEventNotifyControl::kContinue;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESSwitchRaceCompleteEvent* a_event, RE::BSTEventSource<RE::TESSwitchRaceCompleteEvent>*) override
		{
			if (a_event && a_event->subject && a_event->subject->IsPlayerRef()) {
				Manager::Get().MarkDirty();
			}
			return RE::BSEventNotifyControl::kContinue;
		}

		// I preferiti si cambiano dai menu: ricontrolliamo quando se ne chiude uno.
		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
		{
			if (a_event && !a_event->opening &&
				(a_event->menuName == RE::InventoryMenu::MENU_NAME ||
					a_event->menuName == RE::FavoritesMenu::MENU_NAME ||
					a_event->menuName == RE::ContainerMenu::MENU_NAME ||
					a_event->menuName == RE::BarterMenu::MENU_NAME)) {
				Manager::Get().MarkDirty();
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	struct PlayerUpdateHook
	{
		static void Thunk(RE::PlayerCharacter* a_player, float a_delta)
		{
			func(a_player, a_delta);
			Manager::Get().Update(a_player);
		}

		static void Install()
		{
			REL::Relocation<std::uintptr_t> vtable{ RE::PlayerCharacter::VTABLE[0] };
			func = vtable.write_vfunc(REL::Module::IsVR() ? 0xAF : 0xAD, Thunk);
		}

		static inline REL::Relocation<decltype(Thunk)> func;
	};

	void SetupLog()
	{
		auto folder = SKSE::log::log_directory();
		if (!folder) {
			return;
		}
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>((*folder / "PreferitiSullaSchiena.log").string(), true);
		auto logger = std::make_shared<spdlog::logger>("log", std::move(sink));
		logger->set_level(spdlog::level::info);
		logger->flush_on(spdlog::level::info);
		spdlog::set_default_logger(std::move(logger));
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_message)
	{
		switch (a_message->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			Events::Register();
			PlayerUpdateHook::Install();
			logs::info("mod pronta");
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
			Manager::Get().Reset();
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			Manager::Get().MarkDirty();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SetupLog();
	SKSE::Init(a_skse);
	return SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
}
