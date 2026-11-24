#include "pch.h"
#include "ItemManager.h"
#include "Lib/Camera.h"
#include "Common/Manager/StorageManager.h"
#include "InventryData.h"
#include <Common/ReadData.h>
#include "Common/Draw/DrawSystem.h"

using namespace DirectX;
using json = nlohmann::json;

ItemManager::ItemManager(const int& itemCount)
	: m_items{}
	, m_num{}
	, m_itemCount{itemCount}
{

	LoadItemData();
}

void ItemManager::Initialize(Canvas&, const GameContext& gameContext)
{
	m_items.reserve(m_itemCount) ;
	for (int i = 0; i < m_itemCount; i++)
	{
		m_items.push_back(std::make_unique<Item>(i, SimpleMath::Vector3{0,0,0}, SimpleMath::Vector3{0,0,0}, nullptr, this));
	}
	for (auto& i : m_items)
	{
		i->Initialize(gameContext);
		// 描画は下のRenderでまとめて行うため、DrawSystemの個別描画から外す。
		DrawSystem::GetInstance()->UnRegisterObject(i.get());
	}

	// ---- シェーダーの作成 ---- //
	auto device = gameContext.deviceResources.GetD3DDevice();

	auto vsBlob = DX::ReadData(L"Resources/Shaders/InstanceVertexShader.cso");

	HRESULT hr = device->CreateVertexShader(
        vsBlob.data(),
        vsBlob.size(),
        nullptr,
        m_instanceVertexShader.ReleaseAndGetAddressOf());

	DX::ThrowIfFailed(hr);

	auto psBlob = DX::ReadData(L"Resources/Shaders/InstancePixelShader.cso");

	hr = device->CreatePixelShader(
        psBlob.data(),
        psBlob.size(),
        nullptr,
        m_instancePixelShader.ReleaseAndGetAddressOf());

	DX::ThrowIfFailed(hr);

    // モデル本来の頂点宣言に、スロット1の行列を追加する。
    m_instanceLayouts.clear();
    for (const auto& setting : m_itemPool)
    {
        auto* model = ObjectLib::GetModel(setting.second.modelName);
        if (!model) continue;
        for (const auto& mesh : model->meshes)
        for (const auto& part : mesh->meshParts)
        {
            auto layout = *part->vbDecl;
            // DirectXTKのCMO頂点宣言はSV_Position、専用VSの入力はPOSITION。
            // コピーした宣言の名前だけを合わせ、元モデルの宣言や配置は変えない。
            for (auto& element : layout)
            {
                if (_stricmp(element.SemanticName, "SV_Position") == 0)
                    element.SemanticName = "POSITION";
            }
            // 4x4行列をfloat4の4行として渡す。1行は16バイト。
            // スロット1の末尾の「1」は、頂点ごとではなくアイテム1個ごとに行列を進める指定。
            for (UINT row = 0; row < 4; ++row)
                layout.push_back({"WORLD", row, DXGI_FORMAT_R32G32B32A32_FLOAT,
                    1, row * 16, D3D11_INPUT_PER_INSTANCE_DATA, 1});
            DX::ThrowIfFailed(device->CreateInputLayout(layout.data(),
                static_cast<UINT>(layout.size()), vsBlob.data(), vsBlob.size(),
                m_instanceLayouts[part.get()].ReleaseAndGetAddressOf()));
        }
    }
    // 全アイテム分の行列を一度だけ確保する。毎フレームCPUから更新するためDYNAMICを使う。
    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.ByteWidth = static_cast<UINT>(sizeof(SimpleMath::Matrix) * m_itemCount);
    desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    DX::ThrowIfFailed(device->CreateBuffer(&desc, nullptr, m_instanceBuffer.ReleaseAndGetAddressOf()));
    // カメラの行列は全アイテム共通なので、頂点バッファとは別の定数バッファに1個だけ置く。
    desc.ByteWidth = sizeof(SimpleMath::Matrix);
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    DX::ThrowIfFailed(device->CreateBuffer(&desc, nullptr, m_viewProjectionBuffer.ReleaseAndGetAddressOf()));
    // 作業用配列も先に確保し、大量ドロップ時のメモリ再確保を避ける。
    m_visibleItems.reserve(m_itemCount);
    m_instanceWorlds.reserve(m_itemCount);
}

void ItemManager::Update(float elapsedTime, SimpleMath::Vector3 pos, const GameContext& gameContext, Camera& camera, const GameState& currentMask)
{
	m_renderOrigin = pos;
	m_num = 0;
	for (auto& i : m_items)
	{
		if (!i->IsActive() || !i->UpdateMask(currentMask)) continue;
		
		if ((i->GetPosition() - pos).Length() < 2.0f)
			i->ChangeState(ItemState::Action);

		i->Update(elapsedTime ,gameContext, camera);	
		i->SetVelocity(MathLib::SetStreeringBehavier(i->GetVelocity(), i->GetPosition(), pos, MAX_SPEED, MAX_FORCE));

		m_num++;
	}
	
}

void ItemManager::Render(const GameContext& gameContext, SimpleMath::Matrix view)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    // ビュー行列を逆変換すると、ビルボードに必要なカメラの位置・上方向が得られる。
    const auto cameraWorld = view.Invert();
    const auto forward = -cameraWorld.Forward();

    // 1. 有効かつプレイヤーから25m以内のアイテムだけを描画対象にする。
    m_visibleItems.clear();
    for (const auto& item : m_items)
    {
        if (!item->IsActive()) continue;
        if ((item->GetPosition() - m_renderOrigin).LengthSquared() > 25.0f * 25.0f) continue;
        m_visibleItems.push_back(item.get());
    }
    if (m_visibleItems.empty()) return;

    // 2. アルファブレンドは描画順で結果が変わるので、アイテム同士を遠い順に並べる。
    std::sort(m_visibleItems.begin(), m_visibleItems.end(), [&](Item* a, Item* b) {
        return (a->GetPosition() - cameraWorld.Translation()).LengthSquared()
            > (b->GetPosition() - cameraWorld.Translation()).LengthSquared();
    });
    // 3. 各アイテムがカメラを向くワールド行列を、並べ替え後と同じ順番で作る。
    m_instanceWorlds.clear();
    for (auto* item : m_visibleItems)
        m_instanceWorlds.push_back(SimpleMath::Matrix::CreateBillboard(
            item->GetBounding()[0]->GetPos(), cameraWorld.Translation(), cameraWorld.Up(), &forward));

    // 4. 行列配列をGPUへ一括転送する。Mapで書き込み先を取得し、Unmapで書き込みを終える。
    // WRITE_DISCARDは以前の内容を破棄する指定。今回描画する分はすべて書き直す。
    D3D11_MAPPED_SUBRESOURCE mapped = {};
    DX::ThrowIfFailed(context->Map(m_instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped));
    memcpy(mapped.pData, m_instanceWorlds.data(), m_instanceWorlds.size() * sizeof(SimpleMath::Matrix));
    context->Unmap(m_instanceBuffer.Get(), 0);
    // HLSL側もrow_majorなので転置は不要。ビュー→射影の行列を共通データとして送る。
    const auto viewProjection = view * Draw::GetInstance().GetRenderingContext().proj;
    DX::ThrowIfFailed(context->Map(m_viewProjectionBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped));
    memcpy(mapped.pData, &viewProjection, sizeof(viewProjection));
    context->Unmap(m_viewProjectionBuffer.Get(), 0);

    // 5. [begin, end)が同じモデルになる区間を探し、その個数分を一度に描画する。
    // メッシュが複数パーツなら、頂点・テクスチャが異なるためパーツごとに描画命令が必要。
    for (size_t begin = 0; begin < m_visibleItems.size();)
    {
        const auto& name = m_visibleItems[begin]->GetModelName();
        size_t end = begin + 1;
        while (end < m_visibleItems.size() && m_visibleItems[end]->GetModelName() == name) ++end;
        auto* model = ObjectLib::GetModel(name);
        if (model)
        for (const auto& mesh : model->meshes)
        for (const auto& part : mesh->meshParts)
        {
            // 元のEffectでモデルのテクスチャを設定してから専用シェーダーへ切り替える。
            part->effect->Apply(context);
            context->VSSetShader(m_instanceVertexShader.Get(), nullptr, 0);
            context->PSSetShader(m_instancePixelShader.Get(), nullptr, 0);
            // VSのregister(b0)へカメラ行列を設定。EffectのApply後に専用設定で上書きする。
            ID3D11Buffer* constants[] = {m_viewProjectionBuffer.Get()};
            context->VSSetConstantBuffers(0, 1, constants);
            context->IASetInputLayout(m_instanceLayouts.at(part.get()).Get());
            // スロット0：全アイテムで共有するモデルの頂点。
            // スロット1：アイテムごとに異なるワールド行列。strideは次の要素までのバイト数。
            ID3D11Buffer* buffers[] = {part->vertexBuffer.Get(), m_instanceBuffer.Get()};
            const UINT strides[] = {part->vertexStride, sizeof(SimpleMath::Matrix)};
            const UINT offsets[] = {0, 0};
            context->IASetVertexBuffers(0, 2, buffers, strides, offsets);
            context->IASetIndexBuffer(part->indexBuffer.Get(), part->indexFormat, 0);
            context->IASetPrimitiveTopology(part->primitiveType);
            // 透明画像を合成し、地形などの深度は参照するがアイテム自身は深度を書き込まない。
            context->OMSetBlendState(gameContext.commonStates.AlphaBlend(), nullptr, 0xFFFFFFFF);
            context->OMSetDepthStencilState(gameContext.commonStates.DepthRead(), 0);
            context->RSSetState(gameContext.commonStates.CullNone());
            ID3D11SamplerState* sampler = gameContext.commonStates.LinearWrap();
            context->PSSetSamplers(0, 1, &sampler);
            // end-begin個を描画し、行列バッファはbegin番目から読む（最後の引数）。
            context->DrawIndexedInstanced(part->indexCount, static_cast<UINT>(end - begin),
                part->startIndex, part->vertexOffset, static_cast<UINT>(begin));
        }
        begin = end;
    }
    // 後続の通常描画へインスタンス用バッファを持ち越さないよう、スロット1を解除する。
    ID3D11Buffer* empty = nullptr;
    const UINT zero = 0;
    context->IASetVertexBuffers(1, 1, &empty, &zero, &zero);
}

void ItemManager::RenderText()
{
}

void ItemManager::RenderBounding([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] SimpleMath::Matrix view)
{

}

void ItemManager::Finalize()
{
	for (auto& i : m_items)
	{
		i->Finalize();
	}
}

void ItemManager::InitItem(SimpleMath::Vector3 pos, ItemMask type, SimpleMath::Vector3 vec, int index)
{
	// NONEは「ドロップなし」を表す。設定を検索したり、プールを消費したりしない。
	// DropFactory以外から呼ばれた場合も、空の種類を未登録エラーにしない。
	if (type == ItemFlag::NONE) return;

	// operator[]は未登録の名前にもデフォルト設定を追加してしまう。
	// 初期化時に存在しなかったモデルを描画しないよう、登録済みの設定だけを使う。
	const auto setting = m_itemPool.find(type);
	if (setting == m_itemPool.end())
		throw std::runtime_error("Item setting is not registered: " + type);

	// 番号指定があったらそれを初期化
	if (index >= 0)
	{
		m_items[index]->Create(pos, &setting->second);
		m_itemMap[type].push_back(m_items[index].get());
		return;
	}
	// なかったら探索して初期化
	auto i = std::find_if(m_items.begin(), m_items.end(), [&](auto& a) {return !a->IsActive();});
	if (i != m_items.end())
	{
		i->get()->Create(pos, &setting->second, vec);
		m_itemMap[type].push_back(i->get());
	}
}

void ItemManager::PostUpdate()
{
}

void ItemManager::DisposeItem(Item* item)
{
	m_itemMap[item->GetType()].erase(
		std::remove(m_itemMap[item->GetType()].begin(), m_itemMap[item->GetType()].end(), item), 
		m_itemMap[item->GetType()].end()
	);
}

void ItemManager::LoadItemData()
{
	// Jsonの読み込み
	std::string str = StorageManager::LoadTextFile("Resources/Jsons/ItemData.json");
	try {
		json _json = json::parse(str);
		if (_json.is_array())
		{
			// 配列の各要素をループ処理
			for (const auto& item : _json)
			{
				if (item.is_object() &&
					item.contains("type") &&
					item.contains("name") &&
					item.contains("model") 
					)
				{
					// アイテムプールの生成
					ItemMask type = item["type"].get<ItemMask>();
					if (type & ItemFlag::WOOD)
					{
						m_itemPool.emplace( type,
							ItemSetting{ 0, ItemFlag::WOOD, item["name"].get<std::string>(), item["model"].get<std::string>() }
						);
					}
					// 肉も初期化前に登録する。ここで漏れると専用入力レイアウトも作られない。
					if (type & ItemFlag::MEAT)
					{
						m_itemPool.emplace(type,
							ItemSetting{ 0, ItemFlag::MEAT, item["name"].get<std::string>(), item["model"].get<std::string>() }
						);
					}
					if (type & ItemFlag::COAL)
					{
						m_itemPool.emplace(type,
							ItemSetting{ 0, ItemFlag::COAL, item["name"].get<std::string>(), item["model"].get<std::string>() }
						);
					}
					if (type & ItemFlag::STONE)
					{
						m_itemPool.emplace(type,
							ItemSetting{ 0, ItemFlag::STONE, item["name"].get<std::string>(), item["model"].get<std::string>() }
						);
					}
					if (type & ItemFlag::LEATHER)
					{
						m_itemPool.emplace(type,
							ItemSetting{ 0, ItemFlag::LEATHER, item["name"].get<std::string>(), item["model"].get<std::string>() }
						);					
					}
					if (type & ItemFlag::BONE)
					{
						m_itemPool.emplace(type,
							ItemSetting{ 0, ItemFlag::BONE, item["name"].get<std::string>(), item["model"].get<std::string>() }
						);					
					}
					if (type & ItemFlag::COIN)
					{
						m_itemPool.emplace(type,
							ItemSetting{ 0, ItemFlag::COIN, item["name"].get<std::string>(), item["model"].get<std::string>() }
						);					
					}
				}
			}
		}
	}
	catch(const json::parse_error& e){
		std::cerr << "解析に失敗" << e.what() << std::endl;
	}
}


