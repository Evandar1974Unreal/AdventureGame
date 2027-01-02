#include "LevelRecipe.h"
#include "Engine/StaticMesh.h"
#include "Misc/SecureHash.h"

namespace
{
	FString Point(const FIntVector& P) { return FString::Printf(TEXT("%d,%d,%d"), P.X, P.Y, P.Z); }
	FBox RoomBox(const FLevelRoom& Room)
	{
		const FVector C(Room.Center);
		return FBox(C - FVector(Room.HalfSize.X + 20, Room.HalfSize.Y + 20, 20),
			C + FVector(Room.HalfSize.X + 20, Room.HalfSize.Y + 20, 320));
	}
	FBox LinkBox(const FLevelLink& Link)
	{
		const FVector A(Link.Start), B(Link.End);
		FBox Box(A.ComponentMin(B), A.ComponentMax(B));
		const bool X = Link.Start.X != Link.End.X;
		Box.Min -= FVector(X ? 0 : 220, X ? 220 : 0, 20);
		Box.Max += FVector(X ? 0 : 220, X ? 220 : 0, 320);
		return Box;
	}
	bool Overlap(const FBox& A, const FBox& B)
	{
		return A.Min.X < B.Max.X && B.Min.X < A.Max.X &&
			A.Min.Y < B.Max.Y && B.Min.Y < A.Max.Y &&
			A.Min.Z < B.Max.Z && B.Min.Z < A.Max.Z;
	}
	int32 GateFor(int32 Child)
	{
		switch (Child) { case 1: return 1; case 3: return 2; case 5: return 4; case 6: return 4; case 7: return 8; default: return 0; }
	}
	FIntPoint Rotate(FIntPoint P, int32 Turns)
	{
		for (int32 I = 0; I < Turns; ++I) { P = FIntPoint(-P.Y, P.X); }
		return P;
	}
	bool ValidSockets(const TArray<FLevelSocket>& Sockets, FIntPoint HalfSize)
	{
		TSet<FName> Ids;
		TSet<FIntPoint> Directions;
		for (const FLevelSocket& Socket : Sockets)
		{
			if (Socket.Id.IsNone() || Socket.Compatibility.IsNone() || Ids.Contains(Socket.Id) ||
				Directions.Contains(Socket.Direction) || FMath::Abs(Socket.Direction.X) + FMath::Abs(Socket.Direction.Y) != 1 ||
				Socket.Offset.X % 10 || Socket.Offset.Y % 10) { return false; }
			if (Socket.Direction.X ? Socket.Offset.X != Socket.Direction.X * HalfSize.X || FMath::Abs(Socket.Offset.Y) > HalfSize.Y - 300 :
				Socket.Offset.Y != Socket.Direction.Y * HalfSize.Y || FMath::Abs(Socket.Offset.X) > HalfSize.X - 300) { return false; }
			Ids.Add(Socket.Id); Directions.Add(Socket.Direction);
		}
		return !Sockets.IsEmpty() && Sockets.Num() <= 4;
	}
	FIntVector Port(const FLevelRoom& Room, const FLevelSocket& Socket)
	{
		return Room.Center + FIntVector(Socket.Offset.X, Socket.Offset.Y, 0);
	}
}

TArray<FLevelSocket> FLevelModule::GetSockets() const
{
	TArray<FLevelSocket> Result = Sockets;
	if (Result.IsEmpty())
	{
		const FIntPoint Directions[] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
		for (int32 I = 0; I < 4; ++I)
		{
			FLevelSocket Socket;
			Socket.Id = FName(*FString::Printf(TEXT("Port_%d"), I));
			Socket.Direction = Directions[I];
			Socket.Offset = FIntPoint(Socket.Direction.X * HalfSize.X, Socket.Direction.Y * HalfSize.Y);
			Result.Add(Socket);
		}
	}
	Result.Sort([](const FLevelSocket& A, const FLevelSocket& B) { return A.Id.ToString() < B.Id.ToString(); });
	return Result;
}

bool FLevelSettings::Validate(FString& Error) const
{
	if (RoomCount < 8 || RoomCount > 64 || Extent < 12000 || Extent > 100000 ||
		SearchBudget < RoomCount || SearchBudget > 200000 || CorridorLength < 1000 ||
		CorridorLength > 3000 || ElevationHeight != 320)
	{
		Error = TEXT("Settings require 8-64 rooms, extent 12000-100000, bounded search, corridor 1000-3000, and 320-unit elevations.");
		return false;
	}
	return true;
}

FString FLevelSettings::Canonical() const
{
	return FString::Printf(TEXT("%d,%d,%d,%d,%d"), RoomCount, Extent, SearchBudget, CorridorLength, ElevationHeight);
}

bool ULevelModuleCatalog::Validate(FString& Error) const
{
	if (Version < 1 || Modules.IsEmpty() || Modules.Num() > 128)
	{
		Error = TEXT("Catalog is empty or has an unsupported version.");
		return false;
	}
	TSet<FName> Ids;
	for (const FLevelModule& Module : Modules)
	{
		if (Module.Id.IsNone() || Ids.Contains(Module.Id) || Module.HalfSize.X < 500 || Module.HalfSize.Y < 500 ||
			Module.HalfSize.X > 2000 || Module.HalfSize.Y > 2000 ||
			Module.HalfSize.X % 10 || Module.HalfSize.Y % 10 ||
			Module.DetailTransforms.Num() != Module.DetailMeshes.Num() || Module.DetailMeshes.Num() > 256 ||
			!ValidSockets(Module.GetSockets(), Module.HalfSize))
		{
			Error = TEXT("Catalog requires unique IDs, quantized half sizes 500-2000, and paired detail meshes/transforms.");
			return false;
		}
		Ids.Add(Module.Id);
		for (int32 I = 0; I < Module.DetailMeshes.Num(); ++I)
		{
			if (Module.DetailMeshes[I].IsNull() || !Module.DetailTransforms[I].IsValid())
			{
				Error = FString::Printf(TEXT("Invalid detail in module %s."), *Module.Id.ToString());
				return false;
			}
		}
	}
	return true;
}

FString ULevelModuleCatalog::Fingerprint() const
{
	TArray<FLevelModule> Ordered = Modules;
	Ordered.Sort([](const FLevelModule& A, const FLevelModule& B) { return A.Id.ToString() < B.Id.ToString(); });
	FString Text = FString::Printf(TEXT("catalog:%d;"), Version);
	for (const FLevelModule& Module : Ordered)
	{
		Text += FString::Printf(TEXT("%s:%d,%d;"), *Module.Id.ToString(), Module.HalfSize.X, Module.HalfSize.Y);
		for (const FLevelSocket& Socket : Module.GetSockets())
		{
			Text += FString::Printf(TEXT("%s:%d,%d:%d,%d:%s;"), *Socket.Id.ToString(), Socket.Direction.X, Socket.Direction.Y,
				Socket.Offset.X, Socket.Offset.Y, *Socket.Compatibility.ToString());
		}
		for (int32 I = 0; I < Module.DetailMeshes.Num(); ++I)
		{
			Text += Module.DetailMeshes[I].ToSoftObjectPath().ToString() + TEXT(":") + Module.DetailTransforms[I].ToString() + TEXT(";");
		}
	}
	return FLevelArchitect::Digest(Text);
}

ULevelModuleCatalog* ULevelModuleCatalog::CreatePrototype(UObject* Outer)
{
	ULevelModuleCatalog* Catalog = NewObject<ULevelModuleCatalog>(Outer);
	for (int32 I = 0; I < 3; ++I)
	{
		FLevelModule Module;
		Module.Id = FName(*FString::Printf(TEXT("Prototype_%d"), I));
		Module.HalfSize = FIntPoint(600 + I * 100, 600);
		Catalog->Modules.Add(Module);
	}
	return Catalog;
}

ULevelModuleCatalog* ULevelModuleCatalog::CreateSciFi(UObject* Outer, UStaticMesh* FloorMesh)
{
	if (!FloorMesh || !FMath::IsNearlyEqual(FloorMesh->GetBounds().BoxExtent.X * 2, 740.0, 0.1) ||
		!FMath::IsNearlyEqual(FloorMesh->GetBounds().BoxExtent.Y * 2, 340.0, 0.1))
	{
		UE_LOG(LogTemp, Error, TEXT("Sci-fi catalog requires the audited 740 x 340 hallway floor mesh."));
		return nullptr;
	}
	ULevelModuleCatalog* Catalog = NewObject<ULevelModuleCatalog>(Outer);
	const FIntPoint Counts[] = { FIntPoint(2, 4), FIntPoint(2, 6), FIntPoint(3, 4) };
	for (const FIntPoint Count : Counts)
	{
		FLevelModule Module;
		Module.Id = FName(*FString::Printf(TEXT("SciFi_Hall_%dx%d"), Count.X, Count.Y));
		Module.HalfSize = FIntPoint(Count.X * 370, Count.Y * 170);
		for (int32 X = 0; X < Count.X; ++X)
		{
			for (int32 Y = 0; Y < Count.Y; ++Y)
			{
				const FVector Location(-Module.HalfSize.X + (X + 1) * 740, -Module.HalfSize.Y + Y * 340,
					0.5 - FloorMesh->GetBounds().Origin.Z - FloorMesh->GetBounds().BoxExtent.Z);
				Module.DetailMeshes.Add(FloorMesh);
				Module.DetailTransforms.Add(FTransform(Location));
			}
		}
		Catalog->Modules.Add(Module);
	}
	return Catalog;
}

bool FLevelRecipe::GetSeed(int32& OutSeed, FString& Error) const
{
	const int64 Value = (int64(Mission) - 1) * 11 + Base;
	if (Mission < 1 || Base < 1 || Base > 11 || Value > MAX_int32 ||
		(GeneratorVersion != 1 && GeneratorVersion != 2) || Attempt < 0 || Attempt >= 32)
	{
		Error = TEXT("Invalid mission/base, seed overflow, attempt, or generator version.");
		return false;
	}
	OutSeed = int32(Value);
	return Settings.Validate(Error);
}

FString FLevelRecipe::Canonical() const
{
	return FString::Printf(TEXT("%d:%d:%d:%d:%s:%s"), Mission, Base, GeneratorVersion, Attempt, *CatalogHash, *Settings.Canonical());
}

uint32 FLevelRandom::Next()
{
	State ^= State << 13;
	State ^= State >> 17;
	State ^= State << 5;
	return State;
}

uint32 FLevelRandom::Below(uint32 Bound)
{
	check(Bound > 0);
	const uint32 Threshold = uint32(0u - Bound) % Bound;
	uint32 Value;
	do { Value = Next(); } while (Value < Threshold);
	return Value % Bound;
}

FString FLevelArchitect::Digest(const FString& Text)
{
	const FTCHARToUTF8 Utf8(*Text);
	uint8 Hash[FSHA1::DigestSize];
	FSHA1::HashBuffer(Utf8.Get(), Utf8.Length(), Hash);
	return BytesToHex(Hash, UE_ARRAY_COUNT(Hash));
}

FString FLevelLayout::Canonical() const
{
	FString Text = Recipe.Canonical() + TEXT("\n");
	for (const FLevelRoom& R : Rooms)
	{
		Text += FString::Printf(TEXT("R:%d:%s:%s:%d,%d:%d:%d\n"), R.Id, *R.Module.ToString(),
			*Point(R.Center), R.HalfSize.X, R.HalfSize.Y, R.QuarterTurns, R.RequiredFlags);
		if (Recipe.GeneratorVersion >= 2) { Text += FString::Printf(TEXT("ROLE:%d\n"), int32(R.Role)); }
		for (const FLevelSocket& S : R.Sockets)
		{
			Text += FString::Printf(TEXT("S:%s:%d,%d:%d,%d:%s\n"), *S.Id.ToString(), S.Direction.X, S.Direction.Y,
				S.Offset.X, S.Offset.Y, *S.Compatibility.ToString());
		}
	}
	for (const FLevelLink& L : Links)
	{
		Text += FString::Printf(TEXT("L:%d:%d:%d:%s:%s:%d:%d\n"), L.Id, L.A, L.B,
			*Point(L.Start), *Point(L.End), int32(L.Kind), L.RequiredFlags);
	}
	for (const FLevelPlacement& P : Placements)
	{
		Text += FString::Printf(TEXT("P:%d:%d:%d:%d:%d:%s:%d\n"), P.Id, P.Room, int32(P.Kind),
			P.GrantsFlags, P.RequiredFlags, *Point(P.Offset), P.Variant);
	}
	return Text;
}

bool FLevelArchitect::Generate(const FLevelRecipe& Recipe, const ULevelModuleCatalog& Catalog, FLevelLayout& Out, FString& Error)
{
	int32 Seed = 0;
	if (!Recipe.GetSeed(Seed, Error) || !Catalog.Validate(Error)) { return false; }
	if (Recipe.CatalogHash != Catalog.Fingerprint())
	{
		Error = TEXT("Recipe catalog fingerprint does not match installed catalog.");
		return false;
	}
	FLevelLayout Layout;
	Layout.Recipe = Recipe;
	TArray<FLevelModule> Modules = Catalog.Modules;
	Modules.Sort([](const FLevelModule& A, const FLevelModule& B) { return A.Id.ToString() < B.Id.ToString(); });
	const uint32 Root = uint32(Seed) ^ (uint32(Recipe.Attempt + 1) * 0x9e3779b9u);
	FLevelRandom Topology(Root ^ 0x544f504fu), Encounters(Root ^ 0x454e434fu), Loot(Root ^ 0x4c4f4f54u);
	int32 Budget = Recipe.Settings.SearchBudget;
	const FIntPoint Directions[] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	for (int32 I = 0; I < Recipe.Settings.RoomCount; ++I)
	{
		bool Added = false;
		for (int32 Try = 0; Try < 512 && Budget-- > 0; ++Try)
		{
			const FLevelModule& Module = Modules[Topology.Below(Modules.Num())];
			FLevelRoom Room;
			Room.Id = I;
			Room.Module = Module.Id;
			if (Recipe.GeneratorVersion >= 2) { Room.Role = I == 0 ? ELevelRoomRole::Entrance : I == 3 ? ELevelRoomRole::Generator : ELevelRoomRole::Unassigned; }
			Room.QuarterTurns = Topology.Below(4);
			Room.HalfSize = (Room.QuarterTurns % 2) ? FIntPoint(Module.HalfSize.Y, Module.HalfSize.X) : Module.HalfSize;
			Room.Sockets = Module.GetSockets();
			for (FLevelSocket& Socket : Room.Sockets)
			{
				Socket.Direction = Rotate(Socket.Direction, Room.QuarterTurns);
				Socket.Offset = Rotate(Socket.Offset, Room.QuarterTurns);
			}
			if (I == 0) { Layout.Rooms.Add(Room); Added = true; break; }
			const int32 Parent = I < 8 ? I - 1 : int32(Topology.Below(I));
			const FLevelRoom& Other = Layout.Rooms[Parent];
			const FIntPoint D = Directions[Topology.Below(4)];
			const FLevelSocket* ParentSocket = Other.Sockets.FindByPredicate([D](const FLevelSocket& S) { return S.Direction == D; });
			const FLevelSocket* ChildSocket = Room.Sockets.FindByPredicate([D](const FLevelSocket& S) { return S.Direction == FIntPoint(-D.X, -D.Y); });
			if (!ParentSocket || !ChildSocket || ParentSocket->Compatibility != ChildSocket->Compatibility) { continue; }
			const FIntVector Start = Port(Other, *ParentSocket);
			bool PortUsed = false;
			for (const FLevelLink& Existing : Layout.Links)
			{
				if (Existing.A == Parent && Existing.Start == Start)
				{
					PortUsed = true;
				}
				if (Existing.B == Parent && Existing.End == Start)
				{
					PortUsed = true;
				}
			}
			if (PortUsed) { continue; }
			const FIntVector End = Start + FIntVector(D.X * Recipe.Settings.CorridorLength, D.Y * Recipe.Settings.CorridorLength,
				(I == 4 || I == 6) ? Recipe.Settings.ElevationHeight : 0);
			Room.Center = End - FIntVector(ChildSocket->Offset.X, ChildSocket->Offset.Y, 0);
			Room.RequiredFlags = Other.RequiredFlags | (I < 8 ? GateFor(I) : 0);
			if (FMath::Abs(Room.Center.X) + Room.HalfSize.X > Recipe.Settings.Extent ||
				FMath::Abs(Room.Center.Y) + Room.HalfSize.Y > Recipe.Settings.Extent) { continue; }
			FLevelLink Link;
			Link.Id = Layout.Links.Num();
			Link.A = Parent; Link.B = I;
			Link.Start = Start;
			Link.End = End;
			Link.Kind = I == 4 ? ELevelConnection::Stairs : I == 6 ? ELevelConnection::Lift : ELevelConnection::Corridor;
			Link.RequiredFlags = I < 8 ? GateFor(I) : 0;
			bool Collision = false;
			for (const FLevelRoom& Existing : Layout.Rooms)
			{
				Collision |= Overlap(RoomBox(Room), RoomBox(Existing));
				if (Existing.Id != Parent) { Collision |= Overlap(LinkBox(Link), RoomBox(Existing)); }
			}
			for (const FLevelLink& Existing : Layout.Links)
			{
				Collision |= Overlap(RoomBox(Room), LinkBox(Existing)) || Overlap(LinkBox(Link), LinkBox(Existing));
			}
			if (Collision) { continue; }
			Layout.Rooms.Add(Room); Layout.Links.Add(Link); Added = true; break;
		}
		if (!Added)
		{
			Error = FString::Printf(TEXT("Placement/search budget exhausted at room %d (mission %d base %d attempt %d)."), I, Recipe.Mission, Recipe.Base, Recipe.Attempt);
			return false;
		}
	}
	for (int32 A = 0; A < Layout.Rooms.Num(); ++A)
	{
		for (int32 B = A + 1; B < Layout.Rooms.Num(); ++B)
		{
			const FLevelRoom& First = Layout.Rooms[A];
			const FLevelRoom& Second = Layout.Rooms[B];
			if (First.RequiredFlags != Second.RequiredFlags || First.Center.Z != Second.Center.Z ||
				(First.Center.X == Second.Center.X) == (First.Center.Y == Second.Center.Y)) { continue; }
			const FIntVector Delta = Second.Center - First.Center;
			const FIntVector Direction(FMath::Sign(Delta.X), FMath::Sign(Delta.Y), 0);
			const FLevelSocket* FirstSocket = First.Sockets.FindByPredicate([Direction](const FLevelSocket& S) { return S.Direction == FIntPoint(Direction.X, Direction.Y); });
			const FLevelSocket* SecondSocket = Second.Sockets.FindByPredicate([Direction](const FLevelSocket& S) { return S.Direction == FIntPoint(-Direction.X, -Direction.Y); });
			if (!FirstSocket || !SecondSocket || FirstSocket->Compatibility != SecondSocket->Compatibility) { continue; }
			FLevelLink Link;
			Link.Id = Layout.Links.Num(); Link.A = A; Link.B = B;
			Link.Start = Port(First, *FirstSocket);
			Link.End = Port(Second, *SecondSocket);
			if ((Link.Start.X == Link.End.X) == (Link.Start.Y == Link.End.Y)) { continue; }
			const int32 Length = FMath::Abs(Link.End.X - Link.Start.X) + FMath::Abs(Link.End.Y - Link.Start.Y);
			if (Length < 1000 || Length > 3000 || Topology.Below(3) != 0) { continue; }
			bool Blocked = false;
			for (const FLevelRoom& Room : Layout.Rooms)
			{
				if (Room.Id != A && Room.Id != B) { Blocked |= Overlap(LinkBox(Link), RoomBox(Room)); }
			}
			for (const FLevelLink& Existing : Layout.Links)
			{
				Blocked |= Overlap(LinkBox(Link), LinkBox(Existing));
				Blocked |= (Existing.A == A && Existing.Start == Link.Start) || (Existing.B == A && Existing.End == Link.Start) ||
					(Existing.A == B && Existing.Start == Link.End) || (Existing.B == B && Existing.End == Link.End);
			}
			if (!Blocked) { Layout.Links.Add(Link); }
		}
	}
	auto Place = [&Layout](int32 Room, ELevelFeature Kind, int32 Grants, int32 Requires, FIntVector Offset, int32 Variant = 0)
	{
		FLevelPlacement P;
		P.Id = Layout.Placements.Num(); P.Room = Room; P.Kind = Kind; P.GrantsFlags = Grants;
		P.RequiredFlags = Requires; P.Offset = Offset; P.Variant = Variant;
		Layout.Placements.Add(P);
	};
	Place(0, ELevelFeature::Keycard, 1, 0, FIntVector(250, 250, 60));
	Place(1, ELevelFeature::Switch, 2, 1, FIntVector(250, 250, 60));
	Place(3, ELevelFeature::Power, 16, 2, FIntVector(250, 250, 60), 0);
	Place(3, ELevelFeature::Power, 32, 18, FIntVector(-250, 250, 60), 1);
	Place(3, ELevelFeature::Power, 64, 34, FIntVector(250, -250, 60), 2);
	Place(6, ELevelFeature::Objective, 8, 4, FIntVector(250, 250, 60));
	Place(7, ELevelFeature::Exit, 0, 8, FIntVector(250, 250, 60));
	for (int32 I = 1; I < Layout.Rooms.Num(); ++I)
	{
		Place(I, ELevelFeature::Loot, 0, 0, FIntVector(-250, -250, 40), Loot.Below(3));
		if (I > 7 && Encounters.Below(3) == 0)
		{
			Place(I, ELevelFeature::Enemy, 0, 0, FIntVector(-250, 250, 100), Encounters.Below(3));
		}
	}
	// Keep a guaranteed encounter away from the entrance and mandatory puzzle controls.
	Place(7, ELevelFeature::Enemy, 0, 0, FIntVector(-250, 250, 100), Encounters.Below(3));
	if (!Validate(Layout, Error)) { return false; }
	Layout.Hash = Digest(Layout.Canonical());
	Out = MoveTemp(Layout);
	return true;
}

bool FLevelArchitect::Validate(const FLevelLayout& Layout, FString& Error)
{
	int32 Seed;
	if (!Layout.Recipe.GetSeed(Seed, Error)) { return false; }
	auto Fail = [&Error](const TCHAR* Message) { Error = Message; return false; };
	if (Layout.Rooms.Num() != Layout.Recipe.Settings.RoomCount || Layout.Links.Num() < Layout.Rooms.Num() - 1)
	{
		return Fail(TEXT("Incomplete layout."));
	}
	for (int32 I = 0; I < Layout.Rooms.Num(); ++I)
	{
		const FLevelRoom& R = Layout.Rooms[I];
		const ELevelRoomRole ExpectedRole = Layout.Recipe.GeneratorVersion == 1 ? ELevelRoomRole::Unassigned :
			I == 0 ? ELevelRoomRole::Entrance : I == 3 ? ELevelRoomRole::Generator : ELevelRoomRole::Unassigned;
		if (R.Role != ExpectedRole) { return Fail(TEXT("Invalid versioned room role.")); }
		if (R.Id != I || R.Module.IsNone() || R.HalfSize.X < 500 || R.HalfSize.Y < 500 ||
			R.QuarterTurns < 0 || R.QuarterTurns > 3 || R.RequiredFlags < 0 || R.RequiredFlags > 15 || !ValidSockets(R.Sockets, R.HalfSize) ||
			FMath::Abs(R.Center.X) + R.HalfSize.X > Layout.Recipe.Settings.Extent ||
			FMath::Abs(R.Center.Y) + R.HalfSize.Y > Layout.Recipe.Settings.Extent || R.Center.Z < 0 || R.Center.Z > 640)
		{
			return Fail(TEXT("Invalid room record."));
		}
		for (int32 J = 0; J < I; ++J)
		{
			if (Overlap(RoomBox(R), RoomBox(Layout.Rooms[J]))) { return Fail(TEXT("Overlapping rooms.")); }
		}
	}
	int32 Stairs = 0, Lifts = 0;
	TSet<FString> ConnectedPorts;
	for (int32 I = 0; I < Layout.Links.Num(); ++I)
	{
		const FLevelLink& L = Layout.Links[I];
		if (L.Id != I || !Layout.Rooms.IsValidIndex(L.A) || !Layout.Rooms.IsValidIndex(L.B) || L.A == L.B ||
			L.RequiredFlags < 0 || L.RequiredFlags > 15 || uint8(L.Kind) > uint8(ELevelConnection::Lift) ||
			(L.Start.X == L.End.X) == (L.Start.Y == L.End.Y))
		{
			return Fail(TEXT("Invalid link record."));
		}
		Stairs += L.Kind == ELevelConnection::Stairs; Lifts += L.Kind == ELevelConnection::Lift;
		const FLevelRoom& A = Layout.Rooms[L.A];
		const FLevelRoom& B = Layout.Rooms[L.B];
		const FLevelSocket* ASocket = A.Sockets.FindByPredicate([&](const FLevelSocket& S) { return Port(A, S) == L.Start; });
		const FLevelSocket* BSocket = B.Sockets.FindByPredicate([&](const FLevelSocket& S) { return Port(B, S) == L.End; });
		if (!ASocket || !BSocket || ASocket->Compatibility != BSocket->Compatibility ||
			ASocket->Direction != FIntPoint(-BSocket->Direction.X, -BSocket->Direction.Y) ||
			(L.End.X - L.Start.X) * ASocket->Direction.X + (L.End.Y - L.Start.Y) * ASocket->Direction.Y <= 0)
		{
			return Fail(TEXT("Connection does not match compatible authored sockets."));
		}
		const FString APort = FString::Printf(TEXT("%d:%s"), L.A, *ASocket->Id.ToString());
		const FString BPort = FString::Printf(TEXT("%d:%s"), L.B, *BSocket->Id.ToString());
		if (ConnectedPorts.Contains(APort) || ConnectedPorts.Contains(BPort)) { return Fail(TEXT("Connector used more than once.")); }
		ConnectedPorts.Add(APort); ConnectedPorts.Add(BPort);
		if ((L.Kind == ELevelConnection::Corridor && L.Start.Z != L.End.Z) ||
			(L.Kind != ELevelConnection::Corridor && FMath::Abs(L.End.Z - L.Start.Z) != 320))
		{
			return Fail(TEXT("Invalid elevation transition."));
		}
		for (const FLevelRoom& R : Layout.Rooms)
		{
			if (R.Id != L.A && R.Id != L.B && Overlap(LinkBox(L), RoomBox(R))) { return Fail(TEXT("Corridor intersects a room.")); }
		}
		for (int32 J = 0; J < I; ++J)
		{
			if (Overlap(LinkBox(L), LinkBox(Layout.Links[J]))) { return Fail(TEXT("Overlapping corridors.")); }
		}
	}
	if (Stairs < 1 || Lifts < 1) { return Fail(TEXT("Missing mandatory stairs or lift.")); }
	for (int32 I = 0; I < Layout.Placements.Num(); ++I)
	{
		const FLevelPlacement& P = Layout.Placements[I];
		if (P.Id != I || !Layout.Rooms.IsValidIndex(P.Room) || uint8(P.Kind) > uint8(ELevelFeature::Enemy) ||
			P.Variant < 0 || P.Variant > 2 || P.RequiredFlags < 0 || P.RequiredFlags > 127 ||
			P.GrantsFlags < 0 || P.GrantsFlags > 127 ||
			FMath::Abs(P.Offset.X) + 100 > Layout.Rooms[P.Room].HalfSize.X ||
			FMath::Abs(P.Offset.Y) + 100 > Layout.Rooms[P.Room].HalfSize.Y)
		{
			return Fail(TEXT("Invalid placement record."));
		}
	}
	if (Layout.Recipe.GeneratorVersion >= 2)
	{
		int32 Sources = 0;
		for (const FLevelPlacement& Placement : Layout.Placements)
		{
			if (Placement.Kind != ELevelFeature::Power || Placement.Variant != 0) { continue; }
			++Sources;
			if (Placement.GrantsFlags != 16 || Layout.Rooms[Placement.Room].Role != ELevelRoomRole::Generator)
			{ return Fail(TEXT("Power source must belong to the generator room.")); }
		}
		if (Sources != 1) { return Fail(TEXT("Generator room must contain exactly one power source.")); }
	}
	TArray<FIntPoint> Queue;
	TSet<int32> Seen;
	Queue.Add(FIntPoint(0, 0));
	bool Exit = false;
	TSet<int32> ReachableRooms;
	for (int32 Head = 0; Head < Queue.Num(); ++Head)
	{
		int32 Room = Queue[Head].X, Flags = Queue[Head].Y;
		if ((Flags & 112) == 112) { Flags |= 4; }
		const int32 Code = Room * 128 + Flags;
		if (Seen.Contains(Code)) { continue; }
		Seen.Add(Code);
		if ((Flags & Layout.Rooms[Room].RequiredFlags) != Layout.Rooms[Room].RequiredFlags)
		{
			return Fail(TEXT("A route bypasses a mandatory progression gate."));
		}
		ReachableRooms.Add(Room);
		for (const FLevelPlacement& P : Layout.Placements)
		{
			if (P.Room == Room && (Flags & P.RequiredFlags) == P.RequiredFlags)
			{
				if (P.Kind == ELevelFeature::Exit && (Flags & 8)) { Exit = true; }
				if ((Flags | P.GrantsFlags) != Flags) { Queue.Add(FIntPoint(Room, Flags | P.GrantsFlags)); }
			}
		}
		for (const FLevelLink& L : Layout.Links)
		{
			if ((Flags & L.RequiredFlags) == L.RequiredFlags && (L.A == Room || L.B == Room))
			{
				Queue.Add(FIntPoint(L.A == Room ? L.B : L.A, Flags));
			}
		}
	}
	if (!Exit || ReachableRooms.Num() != Layout.Rooms.Num()) { return Fail(TEXT("Unsolvable progression or unreachable rooms.")); }
	if (!Layout.Hash.IsEmpty() && Layout.Hash != Digest(Layout.Canonical())) { return Fail(TEXT("Layout checksum mismatch.")); }
	return true;
}

bool FLevelArchitect::ApproveMission(int32 Mission, const FLevelSettings& Settings, const ULevelModuleCatalog& Catalog,
	TArray<FLevelLayout>& Out, FString& Error, int32 GeneratorVersion)
{
	if (GeneratorVersion != 1 && GeneratorVersion != 2) { Error = TEXT("Unsupported generator version."); return false; }
	TArray<FLevelLayout> Approved;
	for (int32 Base = 1; Base <= 11; ++Base)
	{
		FLevelRecipe Recipe;
		Recipe.Mission = Mission; Recipe.Base = Base; Recipe.Settings = Settings; Recipe.CatalogHash = Catalog.Fingerprint();
		Recipe.GeneratorVersion = GeneratorVersion;
		bool Good = false;
		for (Recipe.Attempt = 0; Recipe.Attempt < 32; ++Recipe.Attempt)
		{
			FLevelLayout Layout;
			if (Generate(Recipe, Catalog, Layout, Error)) { Approved.Add(MoveTemp(Layout)); Good = true; break; }
		}
		if (!Good) { return false; }
	}
	Out = MoveTemp(Approved);
	Error.Empty();
	return true;
}
