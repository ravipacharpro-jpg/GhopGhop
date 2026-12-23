void GameInformationThread()
{
if (CheckAccess && CheckAccess2 == 1)
         {

if (Alert360 || EnemyisAimingAtYou)
{      
// Blink timer güncelleme
blinkTimer += ImGui::GetIO().DeltaTime;
if (blinkTimer > 0.60f) {
blinkTimer = 0.0f;
blinkState = !blinkState;
}    
}

	if (GameInfo)
	{
		ImGuiStyle &style = ImGui::GetStyle();
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.000f, 0.000f, 0.000f, 0.784f));
		ImGui::SetNextWindowPos(ImVec2(340, 11), ImGuiCond_FirstUseEver, ImVec2(0.15f, 0.1f));
		if (ImGui::Begin(OBFUSCATE("###Gameinformation"), 0, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize))
		{
			auto GWorld = GetWorld();
	        UNetDriver *NetDriver = GWorld ? GWorld->NetDriver : nullptr;

			ImGui::Text(OBFUSCATE("Game Information"));
			ImGui::Separator();
			
			if (GWorld)
			{
				if (NetDriver)
				{
					Textt4 = oxorany("Travelled distance: ");
					Textt5 = oxorany("m (");
					Textt6 = oxorany("m/s)");
					Textt3 = oxorany(" team, real players: ");
					Textt2 = oxorany(" players alive with ");
					stringstream format2stream2;
					stringstream forma2stream;
					format2stream2 << std::fixed << std::setprecision(2) << GameInfovelocity;
					string format2str2 = format2stream2.str();
					forma2stream << std::fixed << std::setprecision(0) << DistanceTravelled;
					string format2str2g = forma2stream.str();
					string Textt = to_string((int)alivePlayerNum) + Textt2 + to_string((int)aliveTeamNum) + Textt3 + to_string((int)OnlinePlayer);
					string Textttt = Textt4 + forma2stream.str() + Textt5 + format2stream2.str() + Textt6;
					ImGui::Text((Textt).c_str());
					ImGui::Text((Textttt).c_str());
					ImGui::Separator();
					ImGui::Text(isMatchFinish.c_str());
					ImGui::SameLine();
                    ImGuiIO &io = ImGui::GetIO();
        (void)io;
					char fpsText[64];
                    sprintf(fpsText, oxorany(" FPS %.2f"), io.Framerate);
                    ImGui::Text(OBFUSCATE("%s"), fpsText);
                    	
					ImGui::End();
				}
				else
				{
					ImGui::Text(OBFUSCATE("Not in match."));
					DistanceTravelled = 0;
				}
			}
		}
		ImGui::PopStyleColor();
		ImGui::PopStyleVar();
	}
}
}
void *GameInformation(void *)
{
	int time = 100;
	vector<float> avgVelo;
	float v1 = 0;
	float v2 = 0;
	while (true)
	{
		if (GameInfo)
		{
			auto GWorld = GetWorld();
			if (GWorld)
			{
				UNetDriver *NetDriver = GWorld->NetDriver;
				if (NetDriver)
				{
					if (g_PlayerCharacter && g_PlayerCharacter->RootComponent)
					{
						auto rootc = g_PlayerCharacter->RootComponent;
						// FVector PlayerPos =
						FVector Pi = rootc->RelativeLocation;
						Pi.Z = 0;
						std::this_thread::sleep_for(std::chrono::milliseconds(UpdateTickValue));
						FVector Pf = rootc->RelativeLocation;
						Pf.Z = 0;

						float displacement = ((GetDistVec(Pf, Pi)) / 100); // metre
						float velocity = ((displacement * 1000) / time);   // m/s
						DistanceTravelled += displacement;
						if (avgVelo.size() < 5)
						{
							avgVelo.push_back(velocity);
						}
						else
						{
							double maxii = *max_element(avgVelo.begin(), avgVelo.end());
							GameInfovelocity = maxii;
							avgVelo.clear();
						}
						GameInfovelocity = velocity;
					}
				}
				else
				{
					std::this_thread::sleep_for(std::chrono::milliseconds(UpdateTickValue));
					g_PlayerCharacter = NULL;
				}
			}
		}
	}
}



void DrawESP(ImDrawList *draw, int screenWidth, int screenHeight)
{

if (CheckAccess && CheckAccess2 == 1)
   {
		GameInformationThread();

		auto Actors = GetActors();
		
		int totalEnemies = 0, totalBots = 0;

		ASTExtraPlayerCharacter *localPlayer = 0;
		ASTExtraPlayerController *localController = 0;


		for (int i = 0; i < Actors.size(); i++)
		{
			auto Actor = Actors[i];
			if (isObjectInvalid(Actor))
				continue;

			if (Actor->IsA(ASTExtraPlayerController::StaticClass()))
			{
				localController = (ASTExtraPlayerController *)Actor;
				break;
			}
		}

		if (localController)
		{
			for (int i = 0; i < Actors.size(); i++)
			{
				auto Actor = Actors[i];
				if (isObjectInvalid(Actor))
					continue;

				if (Actor->IsA(ASTExtraPlayerCharacter::StaticClass()))
				{
					if (((ASTExtraPlayerCharacter *)Actor)->PlayerKey ==
						localController->PlayerKey)
					{
						localPlayer = (ASTExtraPlayerCharacter *)Actor;
						break;
					}
				}
			}

			if (localPlayer)
			{
				g_PlayerController = localController;
				g_PlayerCharacter = localPlayer;
			
			static UPartHitComponent *s_cachedPartHitComp = nullptr;
			static std::vector<float> s_origHitAngles;
			static bool s_bypassFovWasOn = false;
			if (!isObjectInvalid(localPlayer->PartHitComponent))
			{
				auto &angles = localPlayer->PartHitComponent->ConfigCollisionDistSqAngles;
				if (s_cachedPartHitComp != localPlayer->PartHitComponent)
				{
					s_cachedPartHitComp = localPlayer->PartHitComponent;
					s_origHitAngles.clear();
					if (angles.Num() > 0 && Tools::IsPtrValid(&angles[0]))
					{
						for (int j = 0; j < angles.Num(); j++)
							s_origHitAngles.push_back(angles[j].Angle);
					}
				}
				if (BypassFovLimit)
				{
					s_bypassFovWasOn = true;
					if (angles.Num() > 0 && Tools::IsPtrValid(&angles[0]))
					{
						for (int j = 0; j < angles.Num(); j++)
							angles[j].Angle = 180.0f;
					}
				}
				else if (s_bypassFovWasOn)
				{
					s_bypassFovWasOn = false;
					if (angles.Num() > 0 && Tools::IsPtrValid(&angles[0]))
					{
						for (int j = 0; j < angles.Num() && j < (int)s_origHitAngles.size(); j++)
							angles[j].Angle = s_origHitAngles[j];
					}
				}
			}
                
					
						
				FVector ViewPosY{0, 0, 0};
				if (localPlayer)
				{
					ViewPosY = localPlayer->GetBonePos("Head", {});
					ViewPosY.Z += 10.f;
				}

				for (int i = 0; i < Actors.size(); i++)
				{
					auto Actor = Actors[i];
					if (isObjectInvalid(Actor))
						continue;

					D3DMatrix ViewMatrix = GetMatrix(); // 512 Is Static


                                            
			if (BulletPosition)
            {
                 std::string bulletType = GetBulletType(Actor->GetName());
               if (bulletType == "Bullet")  // Sadece gerçek mermileri çiz
                {
                 FVector2D BulletPos;
                  if (BulletPosition && W2S(Actor->K2_GetActorLocation(), &BulletPos))
                  {
               draw->AddCircle(ImVec2(BulletPos.X, BulletPos.Y), 2.f, IM_COL32(255, 0, 0, 255), 6, 1.0f);
                  } 
                }
			}

					if (Actor->IsA(ASTExtraPlayerCharacter::StaticClass()))
				 	{

				        auto Player = (ASTExtraPlayerCharacter *)Actor;		

                        long PlayerBoxClrCf;
                        if (!localController->PlayerCameraManager)
                            continue;

                         FVector screenPos1 = localController->PlayerCameraManager->GetCameraLocation();
                         screenPos1.Z += 320.0f;
                         
                         if (Player->IsInvincible) {
    PlayerBoxClrCf = ImColor(Settings::ESP::Color::Invincible[0], Settings::ESP::Color::Invincible[1], Settings::ESP::Color::Invincible[2], Settings::ESP::Color::Invincible[3]);
                         } else {
     
                         if (!localController->LineOfSightTo(Player, screenPos1, true)) // not visible
                         {

                         if (Player->bEnsure) 
						 {
                          PlayerBoxClrCf = ImColor(Settings::ESP::Color::Bot[0], Settings::ESP::Color::Bot[1], Settings::ESP::Color::Bot[2], Settings::ESP::Color::Bot[3]);
                         }
						 else 
						 {
                          PlayerBoxClrCf = ImColor(Settings::ESP::Color::NoVisible[0], Settings::ESP::Color::NoVisible[1], Settings::ESP::Color::NoVisible[2], Settings::ESP::Color::NoVisible[3]);
                         }

                         }
                         else if (!localController->LineOfSightTo(Actor, {0, 0, 0}, true)) // silent view
                         {

                         if (AutoSilentGodView)
                         {
                          PlayerBoxClrCf = ImColor(Settings::ESP::Color::SilentView[0], Settings::ESP::Color::SilentView[1], Settings::ESP::Color::SilentView[2], Settings::ESP::Color::SilentView[3]);
                         } 
						 else if (Player->bEnsure) 
						 {
                         PlayerBoxClrCf = ImColor(Settings::ESP::Color::Bot[0], Settings::ESP::Color::Bot[1], Settings::ESP::Color::Bot[2], Settings::ESP::Color::Bot[3]);
                         }   
						 else                  
						 {
                         PlayerBoxClrCf = ImColor(Settings::ESP::Color::NoVisible[0], Settings::ESP::Color::NoVisible[1], Settings::ESP::Color::NoVisible[2], Settings::ESP::Color::NoVisible[3]);
                         }    

                         }
                         else if (Player->bEnsure) 
						 {
                         PlayerBoxClrCf = ImColor(Settings::ESP::Color::VisibleBot[0], Settings::ESP::Color::VisibleBot[1], Settings::ESP::Color::VisibleBot[2], Settings::ESP::Color::VisibleBot[3]);
                         } 
						 else 
						 {
                         PlayerBoxClrCf = ImColor(Settings::ESP::Color::Visible[0], Settings::ESP::Color::Visible[1], Settings::ESP::Color::Visible[2], Settings::ESP::Color::Visible[3]);
                         } 
                         }
              												
                         float Distance = localPlayer->GetDistanceTo(Player) / 100.0f;
                         std::string SkipModel = Player->PlayerName.ToString();
                                                                                               
                          if (SkipModel == "ModelTarget")
                          continue;
                                                
                          if (Distance > 650.0f)
                          continue;

                          if (Player->PlayerKey == localController->PlayerKey)
                          continue;

                          if (Player->TeamID == localController->TeamID)
                          continue;
                                             
                          if (Player->bDead)
                          continue;
                                                
                          if (Player->bHidden)
                          continue;

                          if (Player->bEnsure)
                          totalBots++;
                          else
                          totalEnemies++;				
                          
                          	    
                         if (Alert360)
                         {	    
                         // Renk ayarı
                         Alert360Color = blinkState ? IM_COL32(0, 0, 0, 0) : PlayerBoxClrCf;

					    						
                         bool HAXBEYAlert360 = false;
                        FVector MyPosition{0, 0, 0}, EntityPosition{0, 0, 0};
                        ASTExtraVehicleBase* CurrentVehicle = Player->CurrentVehicle;
                        if (CurrentVehicle && CurrentVehicle->RootComponent) {
                            MyPosition = CurrentVehicle->RootComponent->RelativeLocation;
                        } else if (Player->RootComponent) {
                            MyPosition = Player->RootComponent->RelativeLocation;
                        }
                        ASTExtraVehicleBase* CurrentVehicleAI = localPlayer->CurrentVehicle;
                        if (CurrentVehicleAI && CurrentVehicleAI->RootComponent) {
                            EntityPosition = CurrentVehicleAI->RootComponent->RelativeLocation;
                        } else if (localPlayer->RootComponent) {
                            EntityPosition = localPlayer->RootComponent->RelativeLocation;
                        }
                        FVector EntityPos = WorldToRadar(localController->PlayerCameraManager->CameraCache.POV.Rotation.Yaw, MyPosition, EntityPosition, NULL, NULL, Vector3(glWidth, glHeight, 0), HAXBEYAlert360);
                        FVector angle = FVector();
                        Vector3 toEntity = Vector3((float)(glWidth / 2) - EntityPos.X, (float)(glHeight / 2) - EntityPos.Y, 0.0f);
                        VectorAnglesRadar(toEntity, angle);
                        const auto angle_yaw_rad = DEG2RAD(angle.Y + 180.f);
                        const auto new_point_x = (glWidth / 2) + (30) / 2 * 10 * cosf(angle_yaw_rad);
                        const auto new_point_y = (glHeight / 2) + (30) / 2 * 10 * sinf(angle_yaw_rad);    
                        const float iconSize = 12.0f; // İkon boyutu
                        ImVec2 iconPos = ImVec2(new_point_x - iconSize/2, new_point_y - iconSize/2);                               
							if (Player->Health == 0.00f)
							{
							const float sphereRadius = 4.f;
                          draw->AddCircleFilled(ImVec2(new_point_x, new_point_y), sphereRadius, PlayerBoxClrCf); 
                          } else {
                          if (playerstatus(Player->CurrentStates) == "PARACHUTE")
                          {
                          draw->AddText(iconPos, Alert360Color, ICON_FA_PARACHUTE_BOX); // Paraşüt ikonu (blinking renk
                          } else if (Player->bEnsure)
                        {                     
                        const float sphereRadius = 8.f;
                          draw->AddCircleFilled(ImVec2(new_point_x, new_point_y), sphereRadius, PlayerBoxClrCf); 
                          } else {
                          draw->AddCircle(ImVec2(new_point_x, new_point_y), 8.0f, Alert360Color, 64, 4.0f);
                               }
                              }
                         }
											
						
						auto rootc = Player->RootComponent;
						FVector PlayerPos = *(FVector *)((uintptr_t)rootc + 0x1E4);
						//FVector PlayerPos = Actor->K2_GetActorLocation();
						if (!WorldToScreenPlayer(PlayerPos, Screen, &distanceX, ViewMatrix))
							continue;
									

		    			if (EnemyisAimingAtYou)
			    		{
                         WarnColor = blinkState ? IM_COL32(255, 255, 0, 255) : IM_COL32(255, 0, 0, 255);
					 	 if (playerstatus(Player->CurrentStates) == "Aiming")
				        {
							   std::string aimingtext;
							   aimingtext += "!";
							   aimingtext += " ENEMY IS AIMING AT YOU ";
							   aimingtext += "!";
							   DrawBorderString(font2, 45,aimingtext, glWidth / 2, glHeight / 100 * 20.0f, WarnColor, true);
					    	}
				    	}
																					
																		
															
						if (PlayerDistance)
						{
							std::string DisText = std::to_string((int)Distance) +"m";
							
							int baseOffsetDis = 5.2;

							if (PlayerName)
								baseOffsetDis += 16;
						   if (HealthStyle == 2)
						      baseOffsetDis += 16;
							if (PlayerTeamID)
								baseOffsetDis += 16;
								

							DrawBorderString(font2, Settings::ESP::Size::Distance, DisText, Screen.X, (Screen.Y + Screen.Z) + baseOffsetDis, ImColor(Settings::ESP::Color::Distance[0], Settings::ESP::Color::Distance[1], Settings::ESP::Color::Distance[2], Settings::ESP::Color::Distance[3]), true);
						}	
						
						if (PlayerID)
            {              
              std::string PlayerID = Player->PlayerUID.ToString(); 
              
              int baseOffsetPID = 5.2;

              if (PlayerName)
                baseOffsetPID += 16;
               if (HealthStyle == 2)
                  baseOffsetPID += 16;
              if (PlayerTeamID)
                baseOffsetPID += 16;
                 if (PlayerDistance)
                baseOffsetPID += 16;  

              DrawBorderString(font2, Settings::ESP::Size::PlayerID, PlayerID, Screen.X, (Screen.Y + Screen.Z) + baseOffsetPID, ImColor(Settings::ESP::Color::PlayerID[0], Settings::ESP::Color::PlayerID[1], Settings::ESP::Color::PlayerID[2], Settings::ESP::Color::PlayerID[3]), true);
            }
						
		             if (PlayerTeamID)
						{							
							std::string TeamID = std::to_string((int)Player->TeamID);
							
							int baseOffsetID = 5.2;

							if (PlayerName)
								baseOffsetID += 16;

							DrawBorderString(font2, Settings::ESP::Size::TeamID, TeamID, Screen.X, (Screen.Y + Screen.Z) + baseOffsetID, ImColor(Settings::ESP::Color::TeamID[0], Settings::ESP::Color::TeamID[1], Settings::ESP::Color::TeamID[2], Settings::ESP::Color::TeamID[3]), true);
						}		
						
											
						if (EnemyAiming && playerstatus(Player->CurrentStates) == "Aiming")
						{
							Text = "AIMING";

							int baseOffsetAim = 5.2;

							if (PlayerName)
								baseOffsetAim += 16;
						   if (HealthStyle == 2)
						      baseOffsetAim += 16;
							if (PlayerTeamID)
								baseOffsetAim += 16;
   							if (PlayerDistance)
								baseOffsetAim += 16;			
						    if (PlayerID)	
							   baseOffsetAim += 16;		    

							DrawBorderString(font2, Settings::ESP::Size::Aiming, Text, Screen.X, (Screen.Y + Screen.Z) + baseOffsetAim, ImColor(Settings::ESP::Color::Aiming[0], Settings::ESP::Color::Aiming[1], Settings::ESP::Color::Aiming[2], Settings::ESP::Color::Aiming[3]), true);
						}			
	
							if (PlayerName)
							{
							    std::string NameText;

							    if (Player->bEnsure)
							    {	
  							      NameText = "Bot";  // Bot
							    } 
							    else 
							    {
							      NameText = Player->PlayerName.ToString();  //  PlayerName
							    }

							    if (Player->Health == 0.00f)
							    {			
     							   DrawBorderString(font2, Settings::ESP::Size::PlayerName, NameText, Screen.X, (Screen.Y + Screen.Z) + 5, IM_COL32(255, 255, 255, 255), true);
							    }
							    else
							    {
							        if (Player->bEnsure)
 							       {		
							            DrawBorderString(font2, Settings::ESP::Size::BotName, NameText, Screen.X, (Screen.Y + Screen.Z) + 5, ImColor(Settings::ESP::Color::BotName[0], Settings::ESP::Color::BotName[1], Settings::ESP::Color::BotName[2], Settings::ESP::Color::BotName[3]), true);
							        }
							        else
							        {
							            DrawBorderString(font2, Settings::ESP::Size::PlayerName, NameText, Screen.X, (Screen.Y + Screen.Z) + 5, ImColor(Settings::ESP::Color::PlayerName[0], Settings::ESP::Color::PlayerName[1], Settings::ESP::Color::PlayerName[2], Settings::ESP::Color::PlayerName[3]), true);
							        }
							    }
							}
							
						   
						if (PlayerLine)
						{
						if (Player->Health > 0)
						{
						if (PlayerBox == true)
						{
				DrawLine(glWidth / 2, 0, Screen.X, Screen.Y, PlayerBoxClrCf, Settings::ESP::Size::Line);
				        } else {
			    DrawLine(glWidth / 2, 0, Screen.X, Screen.Y - 27, PlayerBoxClrCf, Settings::ESP::Size::Line);
						}
						}
					    }


					
						if (EnemyWeapon)
						{
							int baseOffsetWp = 22;

							if (HealthStyle == 1)
								baseOffsetWp += 8;


						     std::string weaponname = "Fist";
							if (auto WeaponManagerComponent = Player->WeaponManagerComponent)
							{
								auto PropSlot = WeaponManagerComponent->GetCurrentUsingPropSlot();
								if ((int)PropSlot.GetValue() >= 1 && (int)PropSlot.GetValue() <= 3)
								{
									if (auto CurrentWeaponReplicated = WeaponManagerComponent->CurrentWeaponReplicated)
									{
										weaponname = CurrentWeaponReplicated->GetWeaponName().ToString();
									}
								}
							}
							
										
							auto weaponTextSize = ImGui::CalcTextSize2(weaponname.c_str(), 0, Settings::ESP::Size::EnemyWeapon);							
          
              			if (weaponname == "Fist")
							{
								DrawBorderString(font2, Settings::ESP::Size::EnemyWeapon, weaponname, Screen.X, Screen.Y - baseOffsetWp, IM_COL32(0, 255, 0, 255), true);
							}
							else
							{
						if (playerstatus(Player->CurrentStates) == "RELOADING")
						   {
						DrawBorderString(font2, Settings::ESP::Size::EnemyWeapon, weaponname, Screen.X, Screen.Y - baseOffsetWp, IM_COL32(255, 0, 0, 255), true);
							} else {
						DrawBorderString(font2, Settings::ESP::Size::EnemyWeapon, weaponname, Screen.X, Screen.Y - baseOffsetWp, ImColor(Settings::ESP::Color::EnemyWeapon[0], Settings::ESP::Color::EnemyWeapon[1], Settings::ESP::Color::EnemyWeapon[2], Settings::ESP::Color::EnemyWeapon[3]), true); 
						 }					  
                         }
                         }


						
						if (PlayerHealth)
						{
						if (HealthStyle == 0)
								{
								DrawFilledRectangle(Screen.X - (Screen.Z / 4) - 4, (Screen.Y - 5) + (Screen.Z + 8), 3, (Screen.Z + 8), ImColor(0, 0, 0));

								if (Player->Health > 70.0)
								{
									DrawFilledRectangle(Screen.X - (Screen.Z / 4) - 4, (Screen.Y - 5) + (Screen.Z + 8), 3, (Screen.Z + 8) * Player->Health / Player->HealthMax, ImColor(Settings::ESP::Color::Health1[0], Settings::ESP::Color::Health1[1], Settings::ESP::Color::Health1[2], Settings::ESP::Color::Health1[3]));
								}
								if (Player->Health > 30.0 && Player->Health <= 70.0)
								{
									DrawFilledRectangle(Screen.X - (Screen.Z / 4) - 4, (Screen.Y - 5) + (Screen.Z + 8), 3, (Screen.Z + 8) * Player->Health / Player->HealthMax, ImColor(Settings::ESP::Color::Health2[0], Settings::ESP::Color::Health2[1], Settings::ESP::Color::Health2[2], Settings::ESP::Color::Health2[3]));
								}
								if (Player->Health > 0.0 && Player->Health <= 30.0)
								{
									DrawFilledRectangle(Screen.X - (Screen.Z / 4) - 4, (Screen.Y - 5) + (Screen.Z + 8), 3, (Screen.Z + 8) * Player->Health / Player->HealthMax, ImColor(Settings::ESP::Color::Health3[0], Settings::ESP::Color::Health3[1], Settings::ESP::Color::Health3[2], Settings::ESP::Color::Health3[3]));
								}
								if (Player->Health <= 0)
								{
									DrawFilledRectangle(Screen.X - (Screen.Z / 4) - 4, (Screen.Y - 5) + (Screen.Z + 8), 3, (Screen.Z + 8) * Player->NearDeatchComponent->Breath / Player->NearDeatchComponent->BreathMax, ImColor(Settings::ESP::Color::Health3[0], Settings::ESP::Color::Health3[1], Settings::ESP::Color::Health3[2], Settings::ESP::Color::Health3[3]));
								}
								}


							if (HealthStyle == 1) 
                            {
int CurHP = (int) std::max(0, std::min((int) Player->Health,(int) Player->HealthMax));
int MaxHP = (int) Player->HealthMax;
float healthPercentage = (float) CurHP / MaxHP;
float barWidth = (density / 8.0f) - 58.6f;
float barHeight = barWidth * 1.500f;
barWidth += 45.6f;
ImVec2 barStart = { Screen.X - (barWidth / 2.0f), Screen.Y - 10.0f };
ImVec2 barEndFilled = { barStart.x + barWidth * healthPercentage, barStart.y + barHeight };
ImVec2 barEndRect = { barStart.x + barWidth, barStart.y + barHeight };
ImU32 barColor;

draw->AddRectFilled(barStart, barEndFilled, IM_COL32(0, 0, 0, 255));

if (Player->Health > 70.0)
{
  barColor = IM_COL32(0, 255, 0, 255);
}
if (Player->Health > 30.0 && Player->Health <= 70.0)
{
  barColor = IM_COL32(255, 255, 0, 255);
}
if (Player->Health > 0.0 && Player->Health <= 30.0)
{
  barColor = IM_COL32(255, 0, 0, 255);
}
if (Player->Health <= 0)
{
  barColor = IM_COL32(255, 0, 0, 255);
}
draw->AddRectFilled(barStart, barEndFilled, barColor);
draw->AddRect(barStart, barEndRect, IM_COL32(0, 0, 0, 255), 0.0f, 0, 1.0f);
                           }
						
								if (HealthStyle == 2)
								{
					    int baseOffset = 5.2;
												
							if (PlayerName)
								baseOffset += 16;
					    	if (PlayerTeamID)
								baseOffset += 16;
								
			    Text = std::to_string((int)Player->Health) + " HP";
DrawBorderString(font2, Settings::ESP::Size::TextHealth, Text, Screen.X, (Screen.Y + Screen.Z) + baseOffset, ImColor(Settings::ESP::Color::TextHealth[0], Settings::ESP::Color::TextHealth[1],Settings::ESP::Color::TextHealth[2], Settings::ESP::Color::TextHealth[3]), true);
		
								}
								

								
							}
					
						

			
						if (PlayerBox)
						{
					    	if (BoxVisibilty)
			         			{		
			     				DrawCorneredBox(Screen.X - (Screen.Z / 4) - 2, Screen.Y - 4, (Screen.Z / 2) + 3, Screen.Z + 5, PlayerBoxClrCf, Settings::ESP::Size::Box);
								} else {							
								DrawCorneredBox(Screen.X - (Screen.Z / 4) - 2, Screen.Y - 4, (Screen.Z / 2) + 3, Screen.Z + 5, ImColor(Settings::ESP::Color::Box[0], Settings::ESP::Color::Box[1], Settings::ESP::Color::Box[2], Settings::ESP::Color::Box[3]), Settings::ESP::Size::Box);																
								}
							}
											



						
						if (PlayerSkeleton)
						{
						FVector HeadPos = Player->GetBonePos("Head", {});
						FVector ChestPos = Player->GetBonePos("neck_01", {});
						FVector PelvisPos = Player->GetBonePos("pelvis", {});
						FVector lSholderPos = Player->GetBonePos("upperarm_l", {});
						FVector rSholderPos = Player->GetBonePos("upperarm_r", {});
						FVector lElbowPos = Player->GetBonePos("lowerarm_l", {});
						FVector rElbowPos = Player->GetBonePos("lowerarm_r", {});
						FVector lWristPos = Player->GetBonePos("hand_l", {});
						FVector rWristPos = Player->GetBonePos("hand_r", {});
						FVector lThighPos = Player->GetBonePos("thigh_l", {});
						FVector rThighPos = Player->GetBonePos("thigh_r", {});
						FVector lKneePos = Player->GetBonePos("calf_l", {});
						FVector rKneePos = Player->GetBonePos("calf_r", {});
						FVector lAnklePos = Player->GetBonePos("foot_l", {});
						FVector rAnklePos = Player->GetBonePos("foot_r", {});
						
							HeadPos = HeadPos;
							HeadPos.Z += 2;
							if (!WorldToScreenBone(ViewMatrix, HeadPos, Head, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, ChestPos, Chest, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, PelvisPos, Pelvis, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lSholderPos, lSholder, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rSholderPos, rSholder, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lElbowPos, lElbow, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rElbowPos, rElbow, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lWristPos, lWrist, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rWristPos, rWrist, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lThighPos, lThigh, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rThighPos, rThigh, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lKneePos, lKnee, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rKneePos, rKnee, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, lAnklePos, lAnkle, &Distance))
								continue;
							if (!WorldToScreenBone(ViewMatrix, rAnklePos, rAnkle, &Distance))
								continue;


								DrawCircle(Head.X, Head.Y, Screen.Z / 12, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(Chest.X, Chest.Y, Pelvis.X, Pelvis.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								DrawLine(Chest.X, Chest.Y, lSholder.X, lSholder.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(Chest.X, Chest.Y, rSholder.X, rSholder.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								DrawLine(lSholder.X, lSholder.Y, lElbow.X, lElbow.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(rSholder.X, rSholder.Y, rElbow.X, rElbow.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(lElbow.X, lElbow.Y, lWrist.X, lWrist.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(rElbow.X, rElbow.Y, rWrist.X, rWrist.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								DrawLine(Pelvis.X, Pelvis.Y, lThigh.X, lThigh.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(Pelvis.X, Pelvis.Y, rThigh.X, rThigh.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								// ayak birleşimi penis ustu
								DrawLine(lThigh.X, lThigh.Y, lKnee.X, lKnee.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(rThigh.X, rThigh.Y, rKnee.X, rKnee.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
								DrawLine(lKnee.X, lKnee.Y, lAnkle.X, lAnkle.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);

								DrawLine(rKnee.X, rKnee.Y, rAnkle.X, rAnkle.Y, PlayerBoxClrCf, Settings::ESP::Size::Skeleton);
					
						}

                      }
			
					
					if (GameInformation && localController && localPlayer)
					{			
					if (Actor->IsA(ASTExtraGameStateBase::StaticClass()))
					{
						auto InGame = (ASTExtraGameStateBase *)Actor;
                   
						int TimeRemind;
						alivePlayerNum = InGame->AlivePlayerNum;
						TimeRemind = InGame->ElapsedTime;
						aliveTeamNum = InGame->AliveTeamNum;
						OnlinePlayer = InGame->PlayerNum;
						playerPerTeam = InGame->PlayerNumPerTeam;
				
						if (alivePlayerNum <= 4 && aliveTeamNum == 1)
						{
							isMatchFinish = oxorany("Connected to lobby, please exit.");
						}
						else
						{
							isMatchFinish = oxorany(" In match (") + std::to_string(TimeRemind) + oxorany(" seconds)");
			    			}
				    	}
				    	}
					


		if (ItemsESP || RedzoneESP || CrateBoxESP || WeaponLine)
					{
						classname = GetItemType(Actor->GetName());
						if (classname.find("Unknown") == std::string::npos)
						{
							int nearestdis = 9999;
							FVector PosV = Actor->K2_GetActorLocation();
							float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
							if (!Actor->RootComponent)
								continue;
								
							if (Distance > 80)
                                continue;

							if (!WorldToScreen(PosV, Screen, &distanceX, ViewMatrix))
								continue;

							Text = classname + " " + "(" + to_string((int)Distance) + "m)";

							if (RedzoneESP)
							{
								if (classname == oxorany("-"))
								{
									Text = "Air Bomb";
									Text += " (";
									Text += to_string((int)Distance);
									Text += "m)";
									DrawBorderString(font2, 19, Text, Screen.X, Screen.Y + 10, IM_COL32(255,255,255,255), true);
									ImVec2 p1 = ImVec2(Screen.X, Screen.Y + 5);		  // Bottom point of the triangle (below the base)
									ImVec2 p2 = ImVec2(Screen.X + 7, Screen.Y - 5);	  // Top right point of the triangle
									ImVec2 p3 = ImVec2(Screen.X - 7, Screen.Y - 5);	  // Top left point of the triangle
									draw->AddTriangleFilled(p1, p2, p3, IM_COL32(255,255,255,255)); // Red triangle
								}
							}
							if (classname == oxorany("Airdrop"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::CrateBox, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Airdrop[0], Settings::ESP::ItemColor::Airdrop[1], Settings::ESP::ItemColor::Airdrop[2], Settings::ESP::ItemColor::Airdrop[3]), true);
							}

							if (CrateBoxESP && classname == oxorany("Death Box"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::CrateBox, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::CrateBox[0], Settings::ESP::ItemColor::CrateBox[1], Settings::ESP::ItemColor::CrateBox[2], Settings::ESP::ItemColor::CrateBox[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::AKM && classname == oxorany("AKM"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::AKM, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::AKM[0], Settings::ESP::ItemColor::AKM[1], Settings::ESP::ItemColor::AKM[2], Settings::ESP::ItemColor::AKM[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::M762 && classname == oxorany("M762"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::M762, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::M762[0], Settings::ESP::ItemColor::M762[1], Settings::ESP::ItemColor::M762[2], Settings::ESP::ItemColor::M762[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Mk47Mutant && classname == oxorany("Mk47 Mutant"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Mk47Mutant, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Mk47Mutant[0], Settings::ESP::ItemColor::Mk47Mutant[1], Settings::ESP::ItemColor::Mk47Mutant[2], Settings::ESP::ItemColor::Mk47Mutant[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::DP28 && classname == oxorany("DP28"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::DP28, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::DP28[0], Settings::ESP::ItemColor::DP28[1], Settings::ESP::ItemColor::DP28[2], Settings::ESP::ItemColor::DP28[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Scarl && classname == oxorany("SCAR-L"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Scarl, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Scarl[0], Settings::ESP::ItemColor::Scarl[1], Settings::ESP::ItemColor::Scarl[2], Settings::ESP::ItemColor::Scarl[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::M416 && classname == oxorany("M416"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::M416, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::M416[0], Settings::ESP::ItemColor::M416[1], Settings::ESP::ItemColor::M416[2], Settings::ESP::ItemColor::M416[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::M16A4 && classname == oxorany("M16A4"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::M16A4, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::M16A4[0], Settings::ESP::ItemColor::M16A4[1], Settings::ESP::ItemColor::M16A4[2], Settings::ESP::ItemColor::M16A4[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::G36C && classname == oxorany("G36C"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::G36C, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::G36C[0], Settings::ESP::ItemColor::G36C[1], Settings::ESP::ItemColor::G36C[2], Settings::ESP::ItemColor::G36C[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::QBZ && classname == oxorany("QBZ"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::QBZ, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::QBZ[0], Settings::ESP::ItemColor::QBZ[1], Settings::ESP::ItemColor::QBZ[2], Settings::ESP::ItemColor::QBZ[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::QBU && classname == oxorany("QBU"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::QBU, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::QBU[0], Settings::ESP::ItemColor::QBU[1], Settings::ESP::ItemColor::QBU[2], Settings::ESP::ItemColor::QBU[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::SLR && classname == oxorany("SLR"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::SLR, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::SLR[0], Settings::ESP::ItemColor::SLR[1], Settings::ESP::ItemColor::SLR[2], Settings::ESP::ItemColor::SLR[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Mini14 && classname == oxorany("Mini-14"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Mini14, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Mini14[0], Settings::ESP::ItemColor::Mini14[1], Settings::ESP::ItemColor::Mini14[2], Settings::ESP::ItemColor::Mini14[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::M24 && classname == oxorany("M24"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::M24, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::M24[0], Settings::ESP::ItemColor::M24[1], Settings::ESP::ItemColor::M24[2], Settings::ESP::ItemColor::M24[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Kar98k && classname == oxorany("Kar98k"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Kar98k, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Kar98k[0], Settings::ESP::ItemColor::Kar98k[1], Settings::ESP::ItemColor::Kar98k[2], Settings::ESP::ItemColor::Kar98k[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::PP19Bizon && classname == oxorany("PP19"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Kar98k, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Kar98k[0], Settings::ESP::ItemColor::Kar98k[1], Settings::ESP::ItemColor::Kar98k[2], Settings::ESP::ItemColor::Kar98k[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::ThompsonSMG && classname == oxorany("Tommy Gun"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::ThompsonSMG, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::ThompsonSMG[0], Settings::ESP::ItemColor::ThompsonSMG[1], Settings::ESP::ItemColor::ThompsonSMG[2], Settings::ESP::ItemColor::ThompsonSMG[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::MP5K && classname == oxorany("MP5K"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::MP5K, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::MP5K[0], Settings::ESP::ItemColor::MP5K[1], Settings::ESP::ItemColor::MP5K[2], Settings::ESP::ItemColor::MP5K[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::UMP45 && classname == oxorany("UMP9"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::UMP45, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::UMP45[0], Settings::ESP::ItemColor::UMP45[1], Settings::ESP::ItemColor::UMP45[2], Settings::ESP::ItemColor::UMP45[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Uzi && classname == oxorany("Uzi"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Uzi, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Uzi[0], Settings::ESP::ItemColor::Uzi[1], Settings::ESP::ItemColor::Uzi[2], Settings::ESP::ItemColor::Uzi[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Ammo772 && classname == oxorany("7.62mm"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Ammo772, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Ammo772[0], Settings::ESP::ItemColor::Ammo772[1], Settings::ESP::ItemColor::Ammo772[2], Settings::ESP::ItemColor::Ammo772[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Ammo556 && classname == oxorany("5.56mm"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Ammo556, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Ammo556[0], Settings::ESP::ItemColor::Ammo556[1], Settings::ESP::ItemColor::Ammo556[2], Settings::ESP::ItemColor::Ammo556[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Ammo9mm && classname == oxorany("9mm"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Ammo9mm, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Ammo9mm[0], Settings::ESP::ItemColor::Ammo9mm[1], Settings::ESP::ItemColor::Ammo9mm[2], Settings::ESP::ItemColor::Ammo9mm[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Ammo45acp && classname == oxorany("45ACP"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Ammo45acp, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Ammo45acp[0], Settings::ESP::ItemColor::Ammo45acp[1], Settings::ESP::ItemColor::Ammo45acp[2], Settings::ESP::ItemColor::Ammo45acp[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Holo && classname == oxorany("Holo"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Holo, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Holo[0], Settings::ESP::ItemColor::Holo[1], Settings::ESP::ItemColor::Holo[2], Settings::ESP::ItemColor::Holo[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Scope2x && classname == oxorany("2x scope"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Scope2x, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Scope2x[0], Settings::ESP::ItemColor::Scope2x[1], Settings::ESP::ItemColor::Scope2x[2], Settings::ESP::ItemColor::Scope2x[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Scope3x && classname == oxorany("3x scope"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Scope3x, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Scope3x[0], Settings::ESP::ItemColor::Scope3x[1], Settings::ESP::ItemColor::Scope3x[2], Settings::ESP::ItemColor::Scope3x[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Scope4x && classname == oxorany("4x scope"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Scope4x, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Scope4x[0], Settings::ESP::ItemColor::Scope4x[1], Settings::ESP::ItemColor::Scope4x[2], Settings::ESP::ItemColor::Scope4x[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Scope6x && classname == oxorany("6x scope"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Scope6x, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Scope6x[0], Settings::ESP::ItemColor::Scope6x[1], Settings::ESP::ItemColor::Scope6x[2], Settings::ESP::ItemColor::Scope6x[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Scope8x && classname == oxorany("8x scope"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Scope8x, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Scope8x[0], Settings::ESP::ItemColor::Scope8x[1], Settings::ESP::ItemColor::Scope8x[2], Settings::ESP::ItemColor::Scope8x[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::CantedSight && classname == oxorany("Canted Sight"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::CantedSight, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::CantedSight[0], Settings::ESP::ItemColor::CantedSight[1], Settings::ESP::ItemColor::CantedSight[2], Settings::ESP::ItemColor::CantedSight[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::QuickDrawMagSMGPistol && classname == oxorany("Quickdraw Mag (SMG, Pistols)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::QuickDrawMagSMGPistol, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::QuickDrawMagSMGPistol[0], Settings::ESP::ItemColor::QuickDrawMagSMGPistol[1], Settings::ESP::ItemColor::QuickDrawMagSMGPistol[2], Settings::ESP::ItemColor::QuickDrawMagSMGPistol[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::ExtendedMagSMGPistol && classname == oxorany("Extended Mag (SMG, Pistols)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::ExtendedMagSMGPistol, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::ExtendedMagSMGPistol[0], Settings::ESP::ItemColor::ExtendedMagSMGPistol[1], Settings::ESP::ItemColor::ExtendedMagSMGPistol[2], Settings::ESP::ItemColor::ExtendedMagSMGPistol[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::CompensatorAR && classname == oxorany("Compensator (AR)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::CompensatorAR, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::CompensatorAR[0], Settings::ESP::ItemColor::CompensatorAR[1], Settings::ESP::ItemColor::CompensatorAR[2], Settings::ESP::ItemColor::CompensatorAR[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::VerticalForegrip && classname == oxorany("Vertical foregrip"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::VerticalForegrip, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::VerticalForegrip[0], Settings::ESP::ItemColor::VerticalForegrip[1], Settings::ESP::ItemColor::VerticalForegrip[2], Settings::ESP::ItemColor::VerticalForegrip[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::HalfGrip && classname == oxorany("Half grip"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::HalfGrip, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::HalfGrip[0], Settings::ESP::ItemColor::HalfGrip[1], Settings::ESP::ItemColor::HalfGrip[2], Settings::ESP::ItemColor::HalfGrip[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::LightGrip && classname == oxorany("Light grip"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::LightGrip, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::LightGrip[0], Settings::ESP::ItemColor::LightGrip[1], Settings::ESP::ItemColor::LightGrip[2], Settings::ESP::ItemColor::LightGrip[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::CompensatorSMG && classname == oxorany("Compensator (SMG)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::CompensatorSMG, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::CompensatorSMG[0], Settings::ESP::ItemColor::CompensatorSMG[1], Settings::ESP::ItemColor::CompensatorSMG[2], Settings::ESP::ItemColor::CompensatorSMG[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::TackStockM416Vector && classname == oxorany("Tack stock for M416, Vector"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::TackStockM416Vector, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::TackStockM416Vector[0], Settings::ESP::ItemColor::TackStockM416Vector[1], Settings::ESP::ItemColor::CompensatorSMG[2], Settings::ESP::ItemColor::TackStockM416Vector[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::FlashHiderSMG && classname == oxorany("Flash Hider (SMG)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::FlashHiderSMG, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::FlashHiderSMG[0], Settings::ESP::ItemColor::FlashHiderSMG[1], Settings::ESP::ItemColor::FlashHiderSMG[2], Settings::ESP::ItemColor::FlashHiderSMG[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::ExtendedQuickDrawMagAR && classname == oxorany("Extended Quickdraw Mag (AR)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::ExtendedQuickDrawMagAR, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::ExtendedQuickDrawMagAR[0], Settings::ESP::ItemColor::ExtendedQuickDrawMagAR[1], Settings::ESP::ItemColor::ExtendedQuickDrawMagAR[2], Settings::ESP::ItemColor::ExtendedQuickDrawMagAR[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::ThumbGrip && classname == oxorany("Thumb grip"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::ThumbGrip, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::ThumbGrip[0], Settings::ESP::ItemColor::ThumbGrip[1], Settings::ESP::ItemColor::ThumbGrip[2], Settings::ESP::ItemColor::ThumbGrip[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::FlashHiderSnipers && classname == oxorany("Flash hider (Snipers)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::FlashHiderSnipers, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::FlashHiderSnipers[0], Settings::ESP::ItemColor::FlashHiderSnipers[1], Settings::ESP::ItemColor::FlashHiderSnipers[2], Settings::ESP::ItemColor::FlashHiderSnipers[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::CheekPadSnipers && classname == oxorany("Cheek pad (Snipers)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::CheekPadSnipers, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::CheekPadSnipers[0], Settings::ESP::ItemColor::CheekPadSnipers[1], Settings::ESP::ItemColor::CheekPadSnipers[2], Settings::ESP::ItemColor::CheekPadSnipers[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::BulletLoops && classname == oxorany("Bullet loops (Kar98, Win94)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::BulletLoops, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::BulletLoops[0], Settings::ESP::ItemColor::BulletLoops[1], Settings::ESP::ItemColor::BulletLoops[2], Settings::ESP::ItemColor::BulletLoops[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::SuppressorSnipers && classname == oxorany("Suppressor (Snipers)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::SuppressorSnipers, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::SuppressorSnipers[0], Settings::ESP::ItemColor::SuppressorSnipers[1], Settings::ESP::ItemColor::SuppressorSnipers[2], Settings::ESP::ItemColor::SuppressorSnipers[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::ExtendedQuickDrawMagSMGPistol && classname == oxorany("Extended Quickdraw Mag (SMG, Pistols)"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::ExtendedQuickDrawMagSMGPistol, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::ExtendedQuickDrawMagSMGPistol[0], Settings::ESP::ItemColor::ExtendedQuickDrawMagSMGPistol[1], Settings::ESP::ItemColor::ExtendedQuickDrawMagSMGPistol[2], Settings::ESP::ItemColor::ExtendedQuickDrawMagSMGPistol[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::Pan && classname == oxorany("Pan"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Pan, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Pan[0], Settings::ESP::ItemColor::Pan[1], Settings::ESP::ItemColor::Pan[2], Settings::ESP::ItemColor::Pan[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::Gascan && classname == oxorany("Gas can"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Gascan, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Gascan[0], Settings::ESP::ItemColor::Gascan[1], Settings::ESP::ItemColor::Gascan[2], Settings::ESP::ItemColor::Gascan[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::RedDot && classname == oxorany("Red dot"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::RedDot, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::RedDot[0], Settings::ESP::ItemColor::RedDot[1], Settings::ESP::ItemColor::RedDot[2], Settings::ESP::ItemColor::RedDot[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::BackPack1 && classname == oxorany("Bag 1"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::BackPack1, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::BackPack1[0], Settings::ESP::ItemColor::BackPack1[1], Settings::ESP::ItemColor::BackPack1[2], Settings::ESP::ItemColor::BackPack1[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::BackPack2 && classname == oxorany("Bag 2"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::BackPack2, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::BackPack2[0], Settings::ESP::ItemColor::BackPack2[1], Settings::ESP::ItemColor::BackPack2[2], Settings::ESP::ItemColor::BackPack2[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::BackPack3 && classname == oxorany("Bag 3"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::BackPack3, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::BackPack3[0], Settings::ESP::ItemColor::BackPack3[1], Settings::ESP::ItemColor::BackPack3[2], Settings::ESP::ItemColor::BackPack3[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Armor1 && classname == oxorany("Armor 1"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Armor1, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Armor1[0], Settings::ESP::ItemColor::Armor1[1], Settings::ESP::ItemColor::Armor1[2], Settings::ESP::ItemColor::Armor1[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Armor2 && classname == oxorany("Armor 2"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Armor2, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Armor2[0], Settings::ESP::ItemColor::Armor2[1], Settings::ESP::ItemColor::Armor2[2], Settings::ESP::ItemColor::Armor2[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Armor3 && classname == oxorany("Armor 3"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Armor3, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Armor3[0], Settings::ESP::ItemColor::Armor3[1], Settings::ESP::ItemColor::Armor3[2], Settings::ESP::ItemColor::Armor3[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Helmet1 && classname == oxorany("Helmet 1"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Helmet1, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Helmet1[0], Settings::ESP::ItemColor::Helmet1[1], Settings::ESP::ItemColor::Helmet1[2], Settings::ESP::ItemColor::Helmet1[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Helmet2 && classname == oxorany("Helmet 2"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Helmet2, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Helmet2[0], Settings::ESP::ItemColor::Helmet2[1], Settings::ESP::ItemColor::Helmet2[2], Settings::ESP::ItemColor::Helmet2[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Helmet3 && classname == oxorany("Helmet 3"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Helmet3, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Helmet3[0], Settings::ESP::ItemColor::Helmet3[1], Settings::ESP::ItemColor::Helmet3[2], Settings::ESP::ItemColor::Helmet3[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Grenade && classname == oxorany("Frag"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Grenade, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Grenade[0], Settings::ESP::ItemColor::Grenade[1], Settings::ESP::ItemColor::Grenade[2], Settings::ESP::ItemColor::Grenade[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Smoke && classname == oxorany("Smoke"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Smoke, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Smoke[0], Settings::ESP::ItemColor::Smoke[1], Settings::ESP::ItemColor::Smoke[2], Settings::ESP::ItemColor::Smoke[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Molotov && classname == oxorany("Molotov"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Molotov, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Molotov[0], Settings::ESP::ItemColor::Molotov[1], Settings::ESP::ItemColor::Molotov[2], Settings::ESP::ItemColor::Molotov[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Medkit && classname == oxorany("Med Kit"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Medkit, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Medkit[0], Settings::ESP::ItemColor::Medkit[1], Settings::ESP::ItemColor::Medkit[2], Settings::ESP::ItemColor::Medkit[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::FirstAidKid && classname == oxorany("First Aid Kit"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::FirstAidKid, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::FirstAidKid[0], Settings::ESP::ItemColor::FirstAidKid[1], Settings::ESP::ItemColor::FirstAidKid[2], Settings::ESP::ItemColor::FirstAidKid[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::PainKiller && classname == oxorany("Painkiller"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::PainKiller, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::PainKiller[0], Settings::ESP::ItemColor::PainKiller[1], Settings::ESP::ItemColor::PainKiller[2], Settings::ESP::ItemColor::PainKiller[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::EnergyDrink && classname == oxorany("Energy Drink"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::EnergyDrink, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::EnergyDrink[0], Settings::ESP::ItemColor::EnergyDrink[1], Settings::ESP::ItemColor::EnergyDrink[2], Settings::ESP::ItemColor::EnergyDrink[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::Adrenaline && classname == oxorany("Adrenaline Syringe"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Adrenaline, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Adrenaline[0], Settings::ESP::ItemColor::Adrenaline[1], Settings::ESP::ItemColor::Adrenaline[2], Settings::ESP::ItemColor::Adrenaline[3]), true);
							}

							if (ItemsESP && Settings::ESP::Item::FlareGun && classname == oxorany("Flare Gun"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::FlareGun, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::FlareGun[0], Settings::ESP::ItemColor::FlareGun[1], Settings::ESP::ItemColor::FlareGun[2], Settings::ESP::ItemColor::FlareGun[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::FlareGun && classname == oxorany("Portal"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::FlareGun, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::FlareGun[0], Settings::ESP::ItemColor::FlareGun[1], Settings::ESP::ItemColor::FlareGun[2], Settings::ESP::ItemColor::FlareGun[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::FlareGun && classname == oxorany("Dance Grenade"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::FlareGun, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::FlareGun[0], Settings::ESP::ItemColor::FlareGun[1], Settings::ESP::ItemColor::FlareGun[2], Settings::ESP::ItemColor::FlareGun[3]), true);
							}
							if (ItemsESP && Settings::ESP::Item::FlareAmmo && classname == oxorany("Flare"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::FlareAmmo, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::FlareAmmo[0], Settings::ESP::ItemColor::FlareAmmo[1], Settings::ESP::ItemColor::FlareAmmo[2], Settings::ESP::ItemColor::FlareAmmo[3]), true);
							}
						
						// NearestARAddress = TmpNearestARAddress;
						if (WeaponLine)
						{
						       if (Distance <= 100.0f)
       {

       if (classname == oxorany("AKM"))
       {
        DrawLine(glWidth / 2, 2000, Screen.X, Screen.Y, IM_COL32(255, 0, 0, 255), 2.f);
       }
       if (classname == oxorany("M416"))
       {
        DrawLine(glWidth / 2, 2000, Screen.X, Screen.Y, IM_COL32(255, 0, 0, 255), 2.f);
       }

       if (classname == oxorany("SCAR-L"))
       {
        DrawLine(glWidth / 2, 2000, Screen.X, Screen.Y, IM_COL32(255, 0, 0, 255), 2.f);
       }

       if (classname == oxorany("M762"))
       {       
        DrawLine(glWidth / 2, 2000, Screen.X, Screen.Y, IM_COL32(255, 0, 0, 255), 2.f);
       }
      }
					}
					}
					}
					
				if (SafezoneESP) {
    UGameplayStatics* gGameplayStatics = (UGameplayStatics*)UGameplayStatics::StaticClass();
    std::string classname = Actor->GetName();
    if (classname.find("BP_radiation") != std::string::npos) {
        FVector2D SafeZone;
        FVector PosV = Actor->K2_GetActorLocation();
        float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
        if (gGameplayStatics->ProjectWorldToScreen(
            localController, Actor->RootComponent->RelativeLocation, false, &SafeZone)) {
            std::string s = "Safe Zone Location";
            s += " [";
            s += std::to_string((int)Distance);
            s += "M]";


DrawBorderString(
    font2,                           // The font to use
    Settings::ESP::ItemSize::FlareAmmo, // Font size or scale
    s,                       // The string to draw (converted to C-style string)
    Screen.X,                      // X position (you had SafeZone.Y which is likely incorrect)
    Screen.Y - 10,                 // Y position
    IM_COL32(0, 255, 0, 255),    // Color (white with full opacity)
    true);

        }
    }
}


					if (VehicleESP)
					{
						classname = GetVehicleType(Actor->GetName());
						if (classname.find("Unknown") == std::string::npos)
						{
							FVector PosV = Actor->K2_GetActorLocation();
							float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
							if (!Actor->RootComponent)
								continue;
							if (!WorldToScreen(PosV, Screen, &distanceX, ViewMatrix))
								continue;
							if (classname == oxorany("Plane"))
							{
								Text = classname + " " + "(" + to_string((int)Distance) + "m)";
								DrawBorderString(font2, Settings::ESP::Size::Vehicle, Text, Screen.X, Screen.Y, ImColor(Settings::ESP::Color::Vehicle[0], Settings::ESP::Color::Vehicle[1], Settings::ESP::Color::Vehicle[2], Settings::ESP::Color::Vehicle[3]), true);
							}
							else
							{
								if (Distance > 9 && Distance < 300)
								{
									Text = classname + " " + "(" + to_string((int)Distance) + "m)";
									DrawBorderString(font2, Settings::ESP::Size::Vehicle, Text, Screen.X, Screen.Y, ImColor(Settings::ESP::Color::Vehicle[0], Settings::ESP::Color::Vehicle[1], Settings::ESP::Color::Vehicle[2], Settings::ESP::Color::Vehicle[3]), true);
								}
							}
						}
					}

					if (GrenadeWarningESP)
					{
						classname = GetGrenadeType(Actor->GetName());
						if (classname.find("Unknown") == std::string::npos)
						{

							FVector PosV = Actor->K2_GetActorLocation();
							float Distance = Actor->GetDistanceTo(localPlayer) / 100.f;
							Text = classname + " " + "(" + to_string((int)Distance) + "m)";
							if (!Actor->RootComponent)
								continue;
							if (!WorldToScreenPlayer(PosV, Screen, &distanceX, ViewMatrix))
								continue;
							if (Distance > 100.0f)
								continue;
							if (classname == oxorany("Frag"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Grenade, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Grenade[0], Settings::ESP::ItemColor::Grenade[1], Settings::ESP::ItemColor::Grenade[2], Settings::ESP::ItemColor::Grenade[3]), true);
							}

							if (classname == oxorany("Smoke"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Smoke, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Smoke[0], Settings::ESP::ItemColor::Smoke[1], Settings::ESP::ItemColor::Smoke[2], Settings::ESP::ItemColor::Smoke[3]), true);
							}

							if (classname == oxorany("Burn"))
							{
								DrawBorderString(font2, Settings::ESP::ItemSize::Molotov, Text, Screen.X, Screen.Y + 10, ImColor(Settings::ESP::ItemColor::Molotov[0], Settings::ESP::ItemColor::Molotov[1], Settings::ESP::ItemColor::Molotov[2], Settings::ESP::ItemColor::Molotov[3]), true);
							}
						}
					}
					
				} // Actor Finish

			if (MethodAimLine)
			{
				ASTExtraPlayerCharacter *Target = GetBestLineTarget();
				if (!isObjectInvalid(Target) && !Target->IsInvincible && Tools::IsPtrValid(Target->RootComponent))
				{
					FVector aimBonePos = Target->GetBonePos("Head", {});
					if (!IsValidVector(aimBonePos) || (aimBonePos.X == 0.f && aimBonePos.Y == 0.f && aimBonePos.Z == 0.f))
						aimBonePos = Target->K2_GetActorLocation() + FVector{0.f, 0.f, 60.f};
					aimBonePos.Z += (float)MethodAimPostitionZ;
					ImVec2 aimBonePosSC;
					if (W2S(aimBonePos, (FVector2D *)&aimBonePosSC))
					{
						draw->AddLine(aimBonePosSC, {glWidth / 2.f, FromCenterAimLine ? glHeight / 2.f : (float)glHeight}, ImColor(Settings::ESP::Color::Aimline[0], Settings::ESP::Color::Aimline[1], Settings::ESP::Color::Aimline[2], Settings::ESP::Color::Aimline[3]), Settings::ESP::Size::Aimline);
					}
				}
			}



	    	static bool s_spinWasOn = false;
	    	USceneComponent *SpinMeshContainer = localPlayer ? localPlayer->MeshContainer : nullptr;
	    	if (SpinPlayer)
				{
					s_spinWasOn = true;
					if (SpinMeshContainer)
					{
						if (localPlayer->bIsGunADS)
						{
							SpinMeshContainer->RelativeRotation = {0, 360, 0};
						}
						else
						{
							SpinMeshContainer->RelativeRotation = {0, DanceValue, 0};
							DanceValue += DancerValue;
							if (DanceValue >= 360.0f)
								DanceValue = 0.0f;
							DanceValue += SpinPlayerValue;
						}
					}
				}
				else if (s_spinWasOn)
				{
					s_spinWasOn = false;
					if (SpinMeshContainer)
						SpinMeshContainer->RelativeRotation = {0, 360, 0};
				}
				


			
			if (TotalEnemy)
			{
				ImGuiStyle &style = ImGui::GetStyle();
				style.WindowRounding = 6.0f;
				style.WindowBorderSize = 1.2f;
			float countcolor = ImColor(Settings::ESP::Color::Count[0], Settings::ESP::Color::Count[1], Settings::ESP::Color::Count[2], Settings::ESP::Color::Count[3]);
			
			if (CountStyle == 1)
			{
        
				if (totalEnemies + totalBots > 0)
				{
					auto Flags69 = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar;
					ImVec2 center = ImGui::GetMainViewport()->GetCenter();
					ImGui::SetNextWindowPos(ImVec2(center.x, 80), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
					ImGui::SetNextWindowSize(ImVec2(0, 40));
					if (AimMode == 1 || AimMode == 2 ||AimMode == 3 || AimMode == 4)
					{
						ImGui::PushStyleColor(ImGuiCol_Border, countcolor);
					}
					else
					{
						ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
					}
					ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 200));
					ImGui::Begin(OBFUSCATE("ene1"), 0, Flags69);
					ImGui::PopStyleColor(2);
					ImGui::Text(OBFUSCATE(" Total enemy around you: %d "), totalEnemies + totalBots);
					ImGui::End();
				}
				else
				{
					auto Flags69 = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar;
					ImVec2 center = ImGui::GetMainViewport()->GetCenter();
					ImGui::SetNextWindowPos(ImVec2(center.x, 100), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
					ImGui::SetNextWindowSize(ImVec2(0, 40));

					if (AimMode == 1 || AimMode == 2 ||AimMode == 3 || AimMode == 4)
					{
						ImGui::PushStyleColor(ImGuiCol_Border, countcolor);
					}
					else
					{
						ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
					}
					ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 80));
					ImGui::Begin(OBFUSCATE("ene1"), 0, Flags69);
					ImGui::PopStyleColor(2);
					ImGui::Text(OBFUSCATE(" Total enemy around you: %d "), totalEnemies + totalBots);
					ImGui::End();
                }
               }
               
               		 if (CountStyle == 2)
			{
			if (totalEnemies + totalBots > 0)
				{
					auto Flags69 = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar;
					ImVec2 center = ImGui::GetMainViewport()->GetCenter();
					ImGui::SetNextWindowPos(ImVec2(center.x, 100), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
					ImGui::SetNextWindowSize(ImVec2(0, 40));
					
					if (AimMode == 1 || AimMode == 2 ||AimMode == 3 || AimMode == 4)
	    				{
	 					ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 255));
	    				}
					else
					{
						ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
					}
					ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 180));
					ImGui::Begin(OBFUSCATE("ene2"), 0, Flags69);
					ImGui::PopStyleColor(2);
					ImGui::Text(OBFUSCATE("  BOTS: %d "), totalBots);
					ImGui::SameLine();
					ImGui::Text(OBFUSCATE(" PLAYERS: %d "), totalEnemies);
				} else {
						auto Flags69 = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar;
					ImVec2 center = ImGui::GetMainViewport()->GetCenter();
					ImGui::SetNextWindowPos(ImVec2(center.x, 100), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
					ImGui::SetNextWindowSize(ImVec2(0, 40));
		
						if (AimMode == 1 || AimMode == 2 ||AimMode == 3 || AimMode == 4)
					{
						ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 255));
					}
					else
					{
						ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
					}
					ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 80));
					ImGui::Begin(OBFUSCATE("ene2"), 0, Flags69);
					ImGui::PopStyleColor(2);
					ImGui::Text(OBFUSCATE("  BOTS: %d "), totalBots);
					ImGui::SameLine();
					ImGui::Text(OBFUSCATE(" PLAYERS: %d "), totalEnemies);
					ImGui::End();
				}
				}
				
				               
                         
               		 if (CountStyle == 3)
			{
			if (totalEnemies + totalBots > 0)
				{
						auto Flags69 = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar;
					ImVec2 center = ImGui::GetMainViewport()->GetCenter();
					ImGui::SetNextWindowPos(ImVec2(center.x, 100), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
					ImGui::SetNextWindowSize(ImVec2(0, 40));
		
					if (AimMode == 1 || AimMode == 2 ||AimMode == 3 || AimMode == 4)
					{
						ImGui::PushStyleColor(ImGuiCol_Border, countcolor);
					}
					else
					{
						ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
					}
					ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 180));
					ImGui::Begin(OBFUSCATE("ene3"), 0, Flags69);
					ImGui::PopStyleColor(2);
					ImGui::Text(OBFUSCATE("       Players: %d  "), totalEnemies);
					ImGui::SameLine();
					ImGui::Text(OBFUSCATE(" Bots: %d       "), totalBots);
				} else {
						auto Flags69 = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar;
					ImVec2 center = ImGui::GetMainViewport()->GetCenter();
					ImGui::SetNextWindowPos(ImVec2(center.x, 100), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
					ImGui::SetNextWindowSize(ImVec2(0, 40));
									
					if (AimMode == 1 || AimMode == 2 ||AimMode == 3 || AimMode == 4)
					{
						ImGui::PushStyleColor(ImGuiCol_Border, countcolor);
					}
					else
					{
						ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
					}
					ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 80));
					ImGui::Begin(OBFUSCATE("ene3"), 0, Flags69);
					ImGui::PopStyleColor(2);
		         	ImGui::Text(OBFUSCATE("       Players: %d  "), totalEnemies);
					ImGui::SameLine();
					ImGui::Text(OBFUSCATE(" Bots: %d       "), totalBots);
      				ImGui::End();
				}
				}
		     	} // localPlayer Finish
		     	else
		     	{
		     		g_PlayerController = localController;
		     		g_PlayerCharacter = nullptr;
		     	}
	          } // end of player esp
			}
			else
			{
				g_PlayerController = nullptr;
				g_PlayerCharacter = nullptr;
			}
		}
  }
