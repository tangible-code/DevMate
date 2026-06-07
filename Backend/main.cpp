#include <libwebsockets.h>
#include <signal.h>
#include <stdint.h>
#include <unordered_map>
#include <string>
#include <chrono>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <regex>

#if BACKEND_LINUX

#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>

#else

#include <atlstr.h>

#endif

#include <sqlite3.h>
#include <random>


#include <fmt/format.h>
#include <fmt/args.h>
#include <fmt/ranges.h>


#if _DEBUG
#define Assert(Expression) if(!(Expression)) {*(int *)0 = 0;}
#else
#define Assert(Expression)
#endif

#define PY_SSIZE_T_CLEAN
#ifdef _DEBUG
#undef _DEBUG
#include <python.h>
#define _DEBUG
#else
#include <python.h>
#endif

#include <jansson.h>

#define STRINGFY(X) #X,
#define ENUMFY(X) X,

typedef int32_t int32;
typedef uint32_t uint32;
typedef int32_t bool32;

#define VERB_TYPE(FNC) \
FNC(NONE) \
FNC(POST) \
FNC(GET)

static bool32 Interrupted = 0;

PyObject* Base64ToStringModule = 0, * GetCookieModule = 0, *BinaryToBase64 = 0;
PyObject* GitPyModules = 0, * GitPyTokenModule = 0, * GitPyDataModule = 0, * GitPyRepoDataModule = 0, * GitPyRepoTreeModule = 0, *GitPyFileContent = 0;

void SigintHandler(int Sig)
{
	Interrupted = 1;
}

enum VerbType
{
	VERB_TYPE(ENUMFY)
};

const char* VerbString[] = {
	VERB_TYPE(STRINGFY)
};

const char* CookieStrings[] = {
	"Auth"
};

int32 CookieStringsSize = 1;

const char* LogInStrings[] = {
	"email",
	"password"
};

int32 LogInStringsSize = 2;

const char* RegisterStrings[] = {
	"email",
	"password",
};

int32 RegisterStringsSize = 2;

const char* PopularProjects[] = {
	"row"
};

int32 PopularProjectsSize = 1;

const char* Project[] = {
	"id"
};

int32 ProjectSize = 1;

const char* Item[] = {
	"id",
	"link"
};

int32 ItemSize = 2;

const char* RoleAdd[] = {
	"role"
};

int32 RoleAddSize = 1;

const char* TagAdd[] = {
	"tag"
};

int32 TagAddSize = 1;

const char* OAuth[] = {
	"code"
};

int32 OAuthSize = 1;

const char* Mode[] = {
	"mode"
};

int32 ModeSize = 1;

const char* SkillList[] =
{
	"mode",
	"id"
};

int32 SkillListSize = 2;
const char* RoleUpdate[] =
{
	"role",
	"data"
};

int32 RoleUpdateSize = 2;

const char* UserFormStrings[] = {
	"username",
	"userid",
	"date",
	"email",
	"project_number",
	"role"
};

int32 UserFormStringsSize = 6;

const char* ProjectForm[] =
{
	"title",
	"about",
	"description",
	"role",
	"data",
	"code",
	"visibility",
	"img"
};

int32 ProjectFormSize = 8;

const char* CodeTree[] =
{
	"path"
};

int32 CodeTreeSize = 1;

const char* ProfileShow[] =
{
	"id",
	"type",
	"requestid"
};

int32 ProfileShowSize = 3;

const char* Id[] =
{
	"id"
};

int32 IdSize = 1;

const char* Search[] =
{
	"search",
	"projects",
	"status",
	"html",
	"css",
	"js",
	"react"

};

int32 SearchSize = 7;

const char* Invite[] =
{
	"id",
	"username",
	"role",
	"description"
};

int32 InviteSize = 4;

const char* InviteAction[] =
{
	"response",
	"id"
};


int32 InviteActionSize = 2;

const char* RequestAction[] =
{
	"response",
	"id",
	"requestid"
};

int32 RequestActionSize = 3;

const char* ProjectRequest[] =
{
	"id",
	"message",
	"role",
	"userid"
};

int32 ProjectRequestSize = 4;


const char* DeleteMember[] =
{
	"id",
	"role",
	"projectid"
};

int32 DeleteMemberSize = 3;

std::unordered_map<std::string, std::string> RouteTable =
{
	{"/discussion_page", "mount/discussion_page.html"},
	{"/login_page", "mount/login.html"},
	{"/register_page", "mount/register.html"},
	{"/main_body", "mount/main_body.html"},
	{"/left_drawer", "mount/drawer.html"},
	{"/page", "mount/page.html"},
	{"/user", "mount/user.html"},
	{"/member_request", "mount/member_request.html"},
	{"/project_edit", "mount/project_edit.html"},
	{"/profile_projects", "mount/profile_projects.html"},
	{"/profile_chats", "mount/profile_chats.html"},
	{"/profile_addprojects", "mount/profile_addprojects.html"},
	{"/skill_form", "mount/skill_form.html"},
	{"/user_message", "mount/user_message.html"},
	{"/user_request", "mount/user_request.html"},
	{"/project_popular", "mount/project.html"},
	{"/user_block", "mount/user_block.html"}
};

struct SessionData
{
	VerbType ReqVerb;
	char Route[30];
	const int32 RouteSize = 30;
	lws_spa* PostParser;
	bool ValidCreds;
	json_t* Cookie;
	std::unordered_map<std::string, std::string>* UrlArgs;
	std::unordered_map<std::string, std::string>* Cookies;
	char FileData[2000000];
	int32 Offset = 0;

	std::string LargeData;
	int32 LargeOffset = 0;
};

struct ProjectData
{
	std::string Id;
	std::string Title;
	std::string Tags;
	int32 Status;
	int32 Visiblity;
	std::string UserId;
};

std::vector<ProjectData> RegexProjects;

int32 strccmp(const char* s1, const char* s2)
{
#if BACKEND_LINUX
	return(strcasecmp(s1, s2));
#else
	return(_stricmp(s1, s2));
#endif
}

#if BACKEND_LINUX

static void
ReleaseFileBuffer(void* Memory)
{
	delete[]((char*)Memory);
}

static void*
ReadFileToBuffer(char* Filename, int32* ReadFileSize)
{
	void* Result = 0;

	int32 FileHandle =
		open(Filename, O_RDONLY);

	if (FileHandle != -1)
	{
		struct stat FileStat;
		if (fstat(FileHandle, &FileStat) != -1)
		{
			Result = new char[FileStat.st_size];

			if (Result)
			{
				int32 BytesRead = read(FileHandle, Result, FileStat.st_size);
				if (BytesRead != -1)
				{
					*ReadFileSize = BytesRead;
				}
				else
				{

					delete[]((char*)Result);
					Result = 0;
				}
			}
		}

		close(FileHandle);
	}

	return(Result);
}

#else

static void
ReleaseFileBuffer(void* Memory)
{
	VirtualFree(Memory, 0, MEM_RELEASE);
}

static void*
ReadFileToBuffer(char* Filename, int32* ReadFileSize)
{

	void* Result = 0;

	HANDLE FileHandle =
		CreateFile(CA2CT(Filename), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);

	if (FileHandle != INVALID_HANDLE_VALUE)
	{
		LARGE_INTEGER FileSize;
		if (GetFileSizeEx(FileHandle, &FileSize))
		{
			Result = VirtualAlloc(0, FileSize.QuadPart, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

			if (Result)
			{
				DWORD BytesRead;
				if (ReadFile(FileHandle, Result, FileSize.QuadPart, &BytesRead, 0) == TRUE)
				{
					*ReadFileSize = (int32)BytesRead;
				}
				else
				{

					ReleaseFileBuffer(Result);
					Result = 0;
				}
			}
		}

		CloseHandle(FileHandle);
	}

	return(Result);
}
#endif

void strlower(char *Str)
{
	char* Ptr = Str;

	while ((*Ptr) != '\0')
	{
		*Ptr = tolower((*Ptr));
		++Ptr;
	}
}

static int32
file_callback(void* Data, const char* Name, const char* Filename,
	char* Buf, int Len, lws_spa_fileupload_states State)
{

	SessionData* User = (SessionData*)Data;

	switch (State) {
	case LWS_UFS_OPEN:
	{
		printf("Filename:%s, Name:%s\n", Filename, Name);
		return(0);
	}
	case LWS_UFS_FINAL_CONTENT:
	{
		if (Len) {

			for (int32 Index = 0; Index < Len; ++Index)
			{
				User->FileData[User->Offset + Index] = Buf[Index];
			}

			User->Offset += Len;
		}

		//Done

		printf("File Size: %d\n", User->Offset);

		return(0);
	}
	case LWS_UFS_CONTENT:
	{
		if (Len) {

			for (int32 Index = 0; Index < Len; ++Index)
			{
				User->FileData[User->Offset + Index] = Buf[Index];
			}

			User->Offset += Len;
		}

		return(0);
	}
	case LWS_UFS_CLOSE:
	{
		return(0);
	}
	}

	return(0);
}

static int32 
SqlCallback(void* Storage, int argc, char** argv, char** azColName) {

	if (Storage)
	{
		std::unordered_map<std::string, std::vector<std::string>>* StoragePtr =
			(std::unordered_map<std::string, std::vector<std::string>> *)Storage;

		for (int i = 0; i < argc; i++) {

			if (StoragePtr->find(azColName[i]) == StoragePtr->end())
			{
				StoragePtr->insert({ azColName[i], {} });
			}

			(*StoragePtr)[azColName[i]].push_back((argv[i] ? argv[i] : "NULL"));
		}

	}

	return(0);

}

static int32
SqlExecQuery(sqlite3 *Database, const char *Query, void *Storage)
{
	char* zErrMsg = 0;

	int32 ReturnCode = sqlite3_exec(Database, Query, SqlCallback, Storage, &zErrMsg);
	if (ReturnCode != SQLITE_OK) {
		fprintf(stderr, "SQL error: %s\n", zErrMsg);
		sqlite3_free(zErrMsg);

		return(-1);
	}

	return(0);
}

static void
ParseCookies(lws *Wsi, std::unordered_map<std::string,
	std::string> *Cookies, const char **CookieStrings,
	int32 CookiesSize)
{
	for (int32 Index = 0; Index < CookiesSize; ++Index)
	{
		char Buffer[600];
		size_t BufferSize = 600;
		if (!lws_http_cookie_get(Wsi, CookieStrings[Index], Buffer, &BufferSize))
		{
			Cookies->insert({ CookieStrings[Index], Buffer });
		}
	}
}

struct UrlArg
{
	int32 Argc;
	const char** Argv;
};

static UrlArg
GetUrlArgStrings(SessionData* User)
{
	
	UrlArg Result = {};

	if (!strccmp(User->Route, "/project"))
	{
		Result.Argv = Project;
		Result.Argc = ProjectSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/project/popular"))
	{
		Result.Argv = PopularProjects;
		Result.Argc = PopularProjectsSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/roleadd"))
	{
		Result.Argv = RoleAdd;
		Result.Argc = RoleAddSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/roleaddview"))
	{
		Result.Argv = RoleAdd;
		Result.Argc = RoleAddSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/roletagadd"))
	{
		
		Result.Argv = TagAdd;
		Result.Argc = TagAddSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/addcoverrole"))
	{
		Result.Argv = RoleAdd;
		Result.Argc = RoleAddSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/OAuthCallback"))
	{
		Result.Argv = OAuth;
		Result.Argc = OAuthSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/usertagadd"))
	{
		Result.Argv = TagAdd;
		Result.Argc = TagAddSize;
		return(Result);
		
	}
	else if (!strccmp(User->Route, "/user_skills_list"))
	{
		
		Result.Argv = SkillList;
		Result.Argc = SkillListSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/emptyuserskill"))
	{
		Result.Argv = TagAdd;
		Result.Argc = TagAddSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/roleupdate"))
	{
		Result.Argv = RoleUpdate;
		Result.Argc = RoleUpdateSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/rolerupdate"))
	{
		Result.Argv = RoleUpdate;
		Result.Argc = RoleUpdateSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/item"))
	{
		Result.Argv = Item;
		Result.Argc = ItemSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/code_tree"))
	{
		Result.Argv = CodeTree;
		Result.Argc = CodeTreeSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/file_content"))
	{
		Result.Argv = CodeTree;
		Result.Argc = CodeTreeSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/profile_show"))
	{
		Result.Argv = ProfileShow;
		Result.Argc = ProfileShowSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/user_skills"))
	{
		Result.Argv = Id;
		Result.Argc = IdSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/search_project"))
	{
		Result.Argv = Search;
		Result.Argc = SearchSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/project_page"))
	{
		Result.Argv = Id;
		Result.Argc = IdSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/member"))
	{
		Result.Argv = Id;
		Result.Argc = IdSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/invite_page"))
	{
		Result.Argv = Id;
		Result.Argc = IdSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/action_invite"))
	{
		Result.Argv = InviteAction;
		Result.Argc = InviteActionSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/member_notification"))
	{
		Result.Argv = Id;
		Result.Argc = IdSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/member_request"))
	{
		Result.Argv = Id;
		Result.Argc = IdSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/action_request"))
	{
		Result.Argv = RequestAction;
		Result.Argc = RequestActionSize;
		return(Result);
	}
	else if (!strccmp(User->Route, "/delete_member"))
	{
		Result.Argv = DeleteMember;
		Result.Argc = DeleteMemberSize;
		return(Result);
	}

	return(Result);
}

static void
ParseUrlArgs(lws* Wsi, SessionData* User)
{
	UrlArg ArgData = GetUrlArgStrings(User);
	if (ArgData.Argv)
	{
		int32 ArraySize = ArgData.Argc;

		char Buf[256];
		int32 Len = 256;

		for (int32 Index = 0; Index < ArraySize; ++Index)
		{
			lws_get_urlarg_by_name_safe(Wsi, ArgData.Argv[Index], Buf, Len);

			User->UrlArgs->insert({ ArgData.Argv[Index] , Buf });

			printf("Urlarg: %s\n", Buf);
		}
	}
}

static void
CreatePostParser(lws *Wsi, SessionData *User)
{
	if (!strccmp(User->Route, "/login"))
	{
		User->PostParser = lws_spa_create(Wsi, LogInStrings,
			LogInStringsSize, 1024,
			file_callback, User);
	}
	else if (!strccmp(User->Route, "/register"))
	{
		User->PostParser = lws_spa_create(Wsi, RegisterStrings,
			RegisterStringsSize, 1024,
			file_callback, User);
	}
	else if (!strccmp(User->Route, "/user_form_edit"))
	{
		User->PostParser = lws_spa_create(Wsi, UserFormStrings,
			UserFormStringsSize, 1024,
			file_callback, User);
	}
	else if (!strccmp(User->Route, "/addproject"))
	{
		User->PostParser = lws_spa_create(Wsi, ProjectForm,
			ProjectFormSize, 4096,
			file_callback, User);
	}
	else if (!strccmp(User->Route, "/invite"))
	{
		User->PostParser = lws_spa_create(Wsi, Invite,
			InviteSize, 4096,
			file_callback, User);
	}
	else if (!strccmp(User->Route, "/project_request"))
	{
		User->PostParser = lws_spa_create(Wsi, ProjectRequest,
			ProjectRequestSize, 4096,
			file_callback, User);
	}
}

static void
GetPostData(SessionData *User, std::unordered_map<std::string, std::string> *Data)
{
	if (!strccmp(User->Route, "/login"))
	{
		int32 ArraySize = LogInStringsSize;
		for (int32 Index = 0; Index < ArraySize; ++Index)
		{
			Data->insert({ LogInStrings[Index], (lws_spa_get_string(User->PostParser, Index) ?
				lws_spa_get_string(User->PostParser, Index) : "") });
		}
	}
	else if (!strccmp(User->Route, "/register"))
	{
		int32 ArraySize = RegisterStringsSize;
		for (int32 Index = 0; Index < ArraySize; ++Index)
		{
			Data->insert({ RegisterStrings[Index], (lws_spa_get_string(User->PostParser, Index) ?
				lws_spa_get_string(User->PostParser, Index) : "") });
		}
	}
	else if (!strccmp(User->Route, "/user_form_edit"))
	{
		int32 ArraySize = UserFormStringsSize;
		for (int32 Index = 0; Index < ArraySize; ++Index)
		{
			Data->insert({ UserFormStrings[Index], (lws_spa_get_string(User->PostParser, Index) ?
				lws_spa_get_string(User->PostParser, Index) : "") });
		}
	}
	else if (!strccmp(User->Route, "/addproject"))
	{
		int32 ArraySize = ProjectFormSize;
		for (int32 Index = 0; Index < ArraySize; ++Index)
		{
			Data->insert({ ProjectForm[Index], (lws_spa_get_string(User->PostParser, Index) ?
				lws_spa_get_string(User->PostParser, Index) : "") });
		}
	}
	else if (!strccmp(User->Route, "/invite"))
	{
		int32 ArraySize = InviteSize;
		for (int32 Index = 0; Index < ArraySize; ++Index)
		{
			Data->insert({ Invite[Index], (lws_spa_get_string(User->PostParser, Index) ?
				lws_spa_get_string(User->PostParser, Index) : "") });
		}
	}
	else if (!strccmp(User->Route, "/project_request"))
	{
		int32 ArraySize = ProjectRequestSize;
		for (int32 Index = 0; Index < ArraySize; ++Index)
		{
			Data->insert({ ProjectRequest[Index], (lws_spa_get_string(User->PostParser, Index) ?
				lws_spa_get_string(User->PostParser, Index) : "") });
		}
	}
}

static int32
RouteRequests(lws* Wsi, SessionData* User, std::unordered_map<std::string, std::string>* Table)
{
	if (Table->find(User->Route) != Table->end())
	{
		return lws_serve_http_file(Wsi, (*Table)[User->Route].c_str(), "text/html", 0, 0);
	}

	return(1);
}

static uint32
GenerateToken(int32 Length)
{
	uint32 Result;

	std::random_device Device;
	std::mt19937 MTwister{ Device() };

	uint32 Min = (uint32)std::pow(10, Length - 1);
	uint32 Max = 0;
	for (int32 Rep = 0; Rep < Length; ++Rep)
		Max += (uint32)(pow(10, Rep) * 9);

	std::uniform_int_distribution<uint32> distribution(Min, Max);
	Result = distribution(MTwister);

	return(Result);
}

static int32 
CommonHeaderAndWrite(lws* Wsi, unsigned char *Start, unsigned char **P, unsigned char *End)
{
	if (lws_add_http_common_headers(Wsi, HTTP_STATUS_OK,
		"text/html",
		LWS_ILLEGAL_HTTP_CONTENT_LEN,
		P, End))
		return(1);

	if (lws_finalize_write_http_header(Wsi, Start, P, End))
		return(1);

	lws_callback_on_writable(Wsi);

	return(0);
}

static int32
ParseRequest(lws* Wsi, SessionData* User, std::unordered_map<std::string, std::string>* RequestData, sqlite3 *Database)
{
	uint8_t buf[LWS_PRE + 2048], * start = &buf[LWS_PRE], * p = start,
		* end = &buf[sizeof(buf) - 1];

	if (RequestData)
	{
		if (!strccmp(User->Route, "/user_form_edit"))
		{
			std::string UpdateQuery;

			if (User->ValidCreds)
			{
				fmt::dynamic_format_arg_store<fmt::format_context> Store;
				json_t* UserId = json_object_get(User->Cookie, "user_id");

				std::string QueryFmt = "select * from user where userid={userid};";

				std::string UserIdString(json_string_value(UserId));

				std::string Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString));

				std::unordered_map<std::string, std::vector<std::string>> Storage;

				SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

				Store.push_back(fmt::arg("userid", UserIdString));

				std::string UpdateFmt;

				if (atoi(Storage["oauth"][0].c_str()))
				{
					Store.push_back(fmt::arg("role", (*RequestData)["role"]));
					UpdateFmt = "update user set role='{role}' where userid={userid}";
				}
				else
				{
					Store.push_back(fmt::arg("role", (*RequestData)["role"]));
					Store.push_back(fmt::arg("username", (*RequestData)["username"]));
					UpdateFmt = "update user set role='{role}', username='{username}' where userid={userid}";

				}

				UpdateQuery = fmt::vformat(UpdateFmt, Store);
			}

			SqlExecQuery(Database, UpdateQuery.c_str(), 0);

			if (lws_add_http_header_status(Wsi, 303, &p, end))
				return (1);

			if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Location",
				(unsigned char*)"/",
				1, &p, end))
				return(1);


			if (lws_finalize_write_http_header(Wsi, start, &p, end))
				return(1);

			return(0);
		}
		else if (!strccmp(User->Route, "/addproject"))
		{
			std::string Query = "insert into projects (title, about, description, code, visibility, userid, timestamp, status)"
				" values('{title}', '{about}', '{description}', '{code}', {visibility}, -1, '{timestamp}', 0);";

			std::string Team = "{ \"team\": [] }";

			int32 Visibility;

			if (!strccmp((*RequestData)["visibility"].c_str(), "public"))
			{
				Visibility = 0;
			}
			else if (!strccmp((*RequestData)["visibility"].c_str(), "restricted"))
			{
				Visibility = 1;
			}
			else if (!strccmp((*RequestData)["visibility"].c_str(), "private"))
			{
				Visibility = 2;
			}
			
			auto CurrentTime = std::chrono::system_clock::now();
			auto TimeNow = std::chrono::system_clock::to_time_t(CurrentTime);
			std::tm* LocalTime = std::localtime(&TimeNow);
			std::ostringstream Stream;
			Stream << std::put_time(LocalTime, "%d, %m, %Y  %H:%M");

			std::string Time = Stream.str();

			Query = fmt::format(Query, fmt::arg("title", (*RequestData)["title"]),
				                       fmt::arg("about", (*RequestData)["about"]),
				                       fmt::arg("description", (*RequestData)["description"]),
				                       fmt::arg("code", (*RequestData)["code"]),
				                       fmt::arg("timestamp", Time),
				                       fmt::arg("visibility", std::to_string(Visibility)));

			SqlExecQuery(Database, Query.c_str(), 0);

			printf("Insertion dome\n");

			json_t* UserId = json_object_get(User->Cookie, "user_id");
			std::string UserIdString(json_string_value(UserId));
			json_decref(UserId);
			
			Query = "select * from projects where userid=-1;";

			std::unordered_map<std::string, std::vector<std::string>> Storage;

			SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

			std::string ProjectId = Storage["id"][0];

			std::string Key = fmt::format(fmt::runtime("{userid}#{id}"), fmt::arg("userid", UserIdString), fmt::arg("id", ProjectId));

			Query = "update projects set userid={userid}, img='{key}' where id={id};";
			Query = fmt::format(Query, fmt::arg("userid", UserIdString), fmt::arg("id", ProjectId), fmt::arg("key", Key));

			SqlExecQuery(Database, Query.c_str(), 0);

			printf("Usr id dome\n");

			if (User->Offset > 0)
			{
				const char* SqlQuery = "INSERT INTO imageblob(key, blob) VALUES(?, ?)";
				sqlite3_stmt* Statement;
				int ReturnCode;

				do {
					ReturnCode = sqlite3_prepare(Database, SqlQuery, -1, &Statement, 0);
					if (ReturnCode != SQLITE_OK) {
						break;
					}
					sqlite3_bind_text(Statement, 1, Key.c_str(), -1, SQLITE_STATIC);
					sqlite3_bind_blob(Statement, 2, (const void*)User->FileData, User->Offset, SQLITE_STATIC);


					ReturnCode = sqlite3_step(Statement);
					assert(ReturnCode != SQLITE_ROW);

					ReturnCode = sqlite3_finalize(Statement);


				} while (ReturnCode == SQLITE_SCHEMA);

				char* zErrMsg = 0;

				if (ReturnCode != SQLITE_OK) {
					fprintf(stderr, "SQL error: %s\n", zErrMsg);
					sqlite3_free(zErrMsg);


					if (lws_add_http_header_status(Wsi, 303, &p, end))
						return (1);

					if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Location",
						(unsigned char*)"/user",
						1, &p, end))
						return(1);


					if (lws_finalize_write_http_header(Wsi, start, &p, end))
						return(1);

					return(0);
				}
			}

			json_t* root = json_object();

			json_error_t JsonError;
			json_t* Json = json_loads((*RequestData)["data"].c_str(), 0, &JsonError);

			json_t* JsonSize = json_object_get(Json, "size");

			int32 Size = json_integer_value(JsonSize);
			json_decref(JsonSize);

			json_t* Values = json_object_get(Json, "values");

			for (int32 ValueIndex = 0; ValueIndex < Size; ++ValueIndex)
			{
				json_t* Value = json_array_get(Values, ValueIndex);

				std::string ValueString(json_string_value(Value));

				json_decref(Value);

				json_t* Array = json_array();

				json_object_set_new(root, ValueString.c_str(), Array);
			}

			json_decref(Values);

			json_decref(Json);

			char* Buffer;

			int32 BufferSize = json_dumpb(root, 0, 0, 0);

			Buffer = new char[BufferSize];

			json_dumpb(root, Buffer, BufferSize, 0);

			std::string Result;

			Result.replace(Result.begin(), Result.end(), Buffer, BufferSize);

			delete[] Buffer;

			json_decref(root);

			Query = "update projects set position='{position}' where id={id};";
			Query = fmt::format(Query, fmt::arg("position", Result), fmt::arg("id", ProjectId));

			SqlExecQuery(Database, Query.c_str(), 0);

			root = json_object();
			json_t* Array = json_array();
			json_object_set_new(root, "team", Array);

			BufferSize = json_dumpb(root, 0, 0, 0);

			Buffer = new char[BufferSize];

			json_dumpb(root, Buffer, BufferSize, 0);
			Result.replace(Result.begin(), Result.end(), Buffer, BufferSize);

			delete[] Buffer;

			json_decref(root);

			Query = "update projects set team='{team}' where id={id};";
			Query = fmt::format(Query, fmt::arg("team", Result), fmt::arg("id", ProjectId));

			SqlExecQuery(Database, Query.c_str(), 0);

			Query = "insert into projects{userid} (id) values ({id});";
			Query = fmt::format(Query, fmt::arg("userid", UserIdString), fmt::arg("id", ProjectId));

			SqlExecQuery(Database, Query.c_str(), 0);

			Query = "create table projectnotifications{projectid}(id INTEGER PRIMARY KEY, userid INTEGER, response TEXT, role TEXT);";

			Query = fmt::format(Query, fmt::arg("projectid", ProjectId));

			SqlExecQuery(Database, Query.c_str(), 0);

			Query = "create table projectrequests{projectid}(id INTEGER PRIMARY KEY, userid INTEGER, message TEXT, role TEXT);";

			Query = fmt::format(Query, fmt::arg("projectid", ProjectId));

			SqlExecQuery(Database, Query.c_str(), 0);

			Query = "update projects set team='{team}' where id={projectid};";

				Query = fmt::format(Query, fmt::arg("projectid", ProjectId), fmt::arg("team", Team));

			SqlExecQuery(Database, Query.c_str(), 0);

			Storage.clear();
			Query = "select * from projects where id={projectid};";
			Query = fmt::format(Query, fmt::arg("projectid", ProjectId));
			SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

			for (int32 Index = 0; Index < Storage["id"].size(); ++Index)
			{
				ProjectData Data;
				Data.Id = Storage["id"][Index];
				Data.Status = atoi(Storage["status"][Index].c_str());
				Data.Visiblity = atoi(Storage["visibility"][Index].c_str());
				Data.Title = Storage["title"][Index];
				Data.UserId = Storage["userid"][Index];

				std::string Tags;
				json_t* Root;
				json_error_t JsonError;
				Root = json_loads(Storage["position"][Index].c_str(), 0, &JsonError);

				const char* Key;
				json_t* TagsArray;
				json_object_foreach(Root, Key, TagsArray)
				{
					std::string SectionTags;

					int32 TagIndex;
					json_t* TagValue;
					json_array_foreach(TagsArray, TagIndex, TagValue)
					{
						std::string Tag = json_string_value(TagValue);
						SectionTags += Tag;
						SectionTags += " ";
					}
					Tags += SectionTags;
					Tags += " ";
				}

				json_decref(Root);
				Data.Tags = Tags;

				RegexProjects.push_back(Data);
			}

			if (lws_add_http_header_status(Wsi, 303, &p, end))
				return (1);

			if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Location",
				(unsigned char*)"/user",
				1, &p, end))
				return(1);


			if (lws_finalize_write_http_header(Wsi, start, &p, end))
				return(1);
			return(0);
		}
		else if (!strccmp(User->Route, "/invite"))
		{

			std::string Username = (*RequestData)["username"];
			std::string ProjectId = (*RequestData)["id"];
			std::string Role = (*RequestData)["role"];
			std::string Description = (*RequestData)["description"];

			std::string Query = "select * from user where username='{username}';";
			Query = fmt::format(Query, fmt::arg("username", Username));

			std::unordered_map<std::string, std::vector<std::string>> UserStorage;
			SqlExecQuery(Database, Query.c_str(), (void *)&UserStorage);

			if (!UserStorage["userid"].empty())
			{
				Query = "insert into invites{userid} (projectid, role, description) values(-1, '{role}', '{description}');";
				Query = fmt::format(Query, fmt::arg("role", Role),
					                       fmt::arg("description", Description),
					                       fmt::arg("userid", UserStorage["userid"][0]));
				SqlExecQuery(Database, Query.c_str(), 0);

				Query = "select * from invites{userid} where projectid=-1;";
				Query = fmt::format(Query, fmt::arg("userid", UserStorage["userid"][0]));
				std::unordered_map<std::string, std::vector<std::string>> Storage;
				SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

				Query = "update invites{userid} set projectid={projectid} where projectid=-1;";
				Query = fmt::format(Query, fmt::arg("userid", UserStorage["userid"][0]),
					fmt::arg("projectid", ProjectId));
				SqlExecQuery(Database, Query.c_str(), 0);

				Query = "insert into notifications{userid} (refid, type) values({refid}, 'invites');";
				Query = fmt::format(Query, fmt::arg("refid", Storage["id"][0]), fmt::arg("userid", UserStorage["userid"][0]));
				SqlExecQuery(Database, Query.c_str(), 0);


				if (lws_add_http_header_status(Wsi, 303, &p, end))
					return (1);

				if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Location",
					(unsigned char*)"/user",
					1, &p, end))
					return(1);
			}
			else
			{
				if (lws_add_http_common_headers(Wsi, HTTP_STATUS_OK,
					"text/html",
					LWS_ILLEGAL_HTTP_CONTENT_LEN,
					&p, end))
					return(1);
			}


			if (lws_finalize_write_http_header(Wsi, start, &p, end))
				return(1);
			return(0);
		}
		else if (!strccmp(User->Route, "/project_request"))
		{
			std::string ProjectId = (*RequestData)["id"];
			std::string Message = (*RequestData)["message"];
			std::string Role = (*RequestData)["role"];
			std::string UserId = (*RequestData)["userid"];

			printf("%s, %s, %s, %s", ProjectId.c_str(), Message.c_str(), Role.c_str(), UserId.c_str());

			std::string Query = "insert into projectrequests{id}(userid, message, role) values({userid}, '{message}', '{role}');";
			Query = fmt::format(Query, fmt::arg("userid", UserId), fmt::arg("message", Message),
				fmt::arg("role", Role), fmt::arg("id", ProjectId));
			SqlExecQuery(Database, Query.c_str(), 0);

			if (lws_add_http_header_status(Wsi, 303, &p, end))
				return (1);

			if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Location",
				(unsigned char*)"/user",
				1, &p, end))
				return(1);

			if (lws_finalize_write_http_header(Wsi, start, &p, end))
				return(1);

			return(0);
		}
	}
	else
	{

		if (!strccmp(User->Route, "/empty"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/item"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/main"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/profile"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/user_details"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/user_form"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/user_skills_list"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/usertagadd"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/code_tree"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/file_content"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/profile_show"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/user_skills"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/projects"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/search_project"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/emptyuserskill"))
		{
			std::string Tag((*User->UrlArgs)["tag"].c_str());
			std::string QueryFmt = "delete from skills{userid} where skill='{tag}';";

			json_t* UserId = json_object_get(User->Cookie, "user_id");
			std::string UserIdString(json_string_value(UserId));
			std::string Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString), fmt::arg("tag", Tag));
			SqlExecQuery(Database, Query.c_str(), 0);

			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/repo_list"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/project"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/project/popular"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/roleadd"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/roleaddview"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/roletagadd"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/roleupdate"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/rolerupdate"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/addcoverrole"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/profile_myprojects"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/project_page"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/member"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/notification"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/invite_page"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/action_invite"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/member_notification"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/member_request"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/action_request"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/delete_member"))
		{
			return(CommonHeaderAndWrite(Wsi, start, &p, end));
		}
		else if (!strccmp(User->Route, "/logout"))
		{
			std::string Cookie = "Auth=";
			if (lws_add_http_header_status(Wsi, 303, &p, end))
				return (1);

			if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Location",
				(unsigned char*)"/",
				1, &p, end))
				return(1);

			if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Set-Cookie",
				(unsigned char*)Cookie.c_str(), Cookie.size(), &p, end))
				return 1;


			if (lws_finalize_write_http_header(Wsi, start, &p, end))
				return(1);

			return(0);
		}
		else if (!strccmp(User->Route, "/register_github"))
		{
			void* FileMemory = 0;

			int32 FileSize;
			FileMemory = ReadFileToBuffer((char*)"client", &FileSize);

			if (!FileMemory)
			{
				printf("Failed To read Profile file\n");
				return(-1);
			}

			std::string Client((char*)FileMemory);
			ReleaseFileBuffer(FileMemory);

			std::string RedirectUrlFmt = "https://github.com/login/oauth/authorize?scope=user:email read:user public_repo&client_id={client}";
			fmt::dynamic_format_arg_store<fmt::format_context> Store;
			Store.push_back(fmt::arg("client", Client));

			std::string RedirectUrl = fmt::vformat(RedirectUrlFmt, Store);

			if (lws_add_http_header_status(Wsi, 302, &p, end))
				return (1);

			if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Location",
				(unsigned char*)RedirectUrl.c_str(),
				RedirectUrl.size(), &p, end))
				return(1);

			if (lws_finalize_write_http_header(Wsi, start, &p, end))
				return(1);

			return(0);
		}
		else if (!strccmp(User->Route, "/OAuthCallback"))
		{
			printf("code: %s\n", (*User->UrlArgs)["code"].c_str());

			
			PyObject* Value = 0, * Args = 0;

			if (PyCallable_Check(GitPyTokenModule))
			{
				Args = PyTuple_New(1);
				Value = PyUnicode_FromStringAndSize((*User->UrlArgs)["code"].c_str(), (*User->UrlArgs)["code"].size());
				PyTuple_SetItem(Args, 0, Value);

				Value = PyObject_CallObject(GitPyTokenModule, Args);

				if (!Value)
				{
					PyErr_Print();
					fprintf(stderr, "Return Error\n");
					lws_http_redirect(Wsi, 303, (unsigned char*)"/", 1, &p, end);
				}
			}

			Py_DECREF(Args);

			std::string Token(PyUnicode_AsUTF8(Value));

			Py_DECREF(Value);

			PyObject* DataValue = 0;

			if (PyCallable_Check(GitPyDataModule))
			{

				Args = PyTuple_New(1);
				DataValue = PyUnicode_FromStringAndSize(Token.c_str(), Token.size());
				PyTuple_SetItem(Args, 0, DataValue);

				DataValue = PyObject_CallObject(GitPyDataModule, Args);

				if (!DataValue)
				{
					PyErr_Print();
					fprintf(stderr, "Return Error\n");
					lws_http_redirect(Wsi, 303, (unsigned char*)"/", 1, &p, end);
				}
			}
			std::string Data(PyUnicode_AsUTF8(DataValue));

			Py_DECREF(DataValue);
			Py_DECREF(Args);

			json_t* Json;
			json_error_t JsonError;
			Json = json_loads(Data.c_str(), 0, &JsonError);

			json_t* Email = json_object_get(Json, "email");
			json_t* Username = json_object_get(Json, "username");
			json_t* User_img = json_object_get(Json, "user_img");

			fmt::dynamic_format_arg_store<fmt::format_context> Store;
			Store.push_back(fmt::arg("email", json_string_value(Email)));
			Store.push_back(fmt::arg("username", json_string_value(Username)));
			Store.push_back(fmt::arg("user_img", json_string_value(User_img)));

			std::unordered_map<std::string, std::vector<std::string>> Result;
			std::string Query = "select * from user where email='{email}';";

			Query = fmt::vformat(Query, Store);

			SqlExecQuery(Database, Query.c_str(), (void *)&Result);

			std::string UserId;

			if (Result["email"].empty())
			{
				auto CurrentTime = std::chrono::system_clock::now();
				auto TimeNow = std::chrono::system_clock::to_time_t(CurrentTime);
				std::tm* LocalTime = std::localtime(&TimeNow);
				std::ostringstream Stream;
				Stream << std::put_time(LocalTime, "%d, %m, %Y");

				std::string Time = Stream.str();

				Store.push_back(fmt::arg("store", Time));

				Result.clear();
				Query = "insert into user (email) values('temp@temp');";

				SqlExecQuery(Database, Query.c_str(), 0);

				Query = "select * from user where email='temp@temp';";

				SqlExecQuery(Database, Query.c_str(), (void*)&Result);

				UserId = Result["userid"][0].c_str();

				Query = "update user set email='{email}', username='{username}', user_img='{user_img}', oauth=1, date='{date}' where email='temp@temp';";

				Query = fmt::vformat(Query, Store);

				SqlExecQuery(Database, Query.c_str(), 0);

				Query = "create table skills{userid}(skill TEXT);";

				Query = fmt::format(Query, fmt::arg("userid", UserId));

				SqlExecQuery(Database, Query.c_str(), 0);

				Query = "create table projects{userid}(id INTEGER);";

				Query = fmt::format(Query, fmt::arg("userid", UserId));

				SqlExecQuery(Database, Query.c_str(), 0);

				Query = "create table invites{userid}(id INTEGER PRIMARY KEY, projectid INTEGER, role TEXT, description TEXT);";

				Query = fmt::format(Query, fmt::arg("userid", UserId));

				SqlExecQuery(Database, Query.c_str(), 0);

				Query = "create table notifications{userid}(id INTEGER PRIMARY KEY, refid INTEGER, type TEXT);";

				Query = fmt::format(Query, fmt::arg("userid", UserId));

				SqlExecQuery(Database, Query.c_str(), 0);

				Query = "create table requests{userid}(id INTEGER PRIMARY KEY, userid INTEGER, title TEXT, role TEXT, status TEXT);";

				Query = fmt::format(Query, fmt::arg("userid", UserId));

				SqlExecQuery(Database, Query.c_str(), 0);
			}
			else
			{
				UserId = Result["userid"][0];
			}

			if (PyCallable_Check(GetCookieModule))
			{
				Args = PyTuple_New(2);
				Value = PyUnicode_FromStringAndSize(Token.c_str(), Token.size());
				PyTuple_SetItem(Args, 0, Value);

				Value = PyLong_FromLong(atoi(UserId.c_str()));
				PyTuple_SetItem(Args, 1, Value);

				Value = PyObject_CallObject(GetCookieModule, Args);

				if (!Value)
				{
					PyErr_Print();
					fprintf(stderr, "Return Error\n");
					lws_http_redirect(Wsi, 303, (unsigned char*)"/", 1, &p, end);
				}
			}

			Py_DECREF(Args);

			std::string CookieBase64(PyUnicode_AsUTF8(Value));

			Py_DECREF(Value);

			std::string CookieFmt = "Auth={token}";

			Store.clear();
			Store.push_back(fmt::arg("token", CookieBase64));

			std::string Cookie = fmt::vformat(CookieFmt, Store);


			if (lws_add_http_header_status(Wsi, 303, &p, end))
				return (1);

			if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Location",
				(unsigned char*)"/",
				1, &p, end))
				return(1);

			if (lws_add_http_header_by_name(Wsi, (unsigned char*)"Set-Cookie", 
				(unsigned char*)Cookie.c_str(), Cookie.size(), &p, end))
				return 1;
			

			if (lws_finalize_write_http_header(Wsi, start, &p, end))
				return(1);

			return(0);
		}

		
		if (!RouteRequests(Wsi, User, &RouteTable))
			return(0);
	}

	if (User->ReqVerb == POST && !RequestData)
	{
		return(0);
	}

	return(1);
}


int32
WriteResponse(lws* Wsi, SessionData* User, sqlite3 *Database)
{
	uint8_t buf[LWS_PRE + 15360], * start = &buf[LWS_PRE], * p = start,
		* end = &buf[sizeof(buf) - 1];
	int32 n;

	if (!strccmp(User->Route, "/empty"))
	{
		n = LWS_WRITE_HTTP_FINAL;

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "");


		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/main"))
	{
		void* FileMemory = 0;

		int32 FileSize;
		FileMemory = ReadFileToBuffer((char*)"mount/templates/main_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);


		Assert(FileSize < 4096);

		n = LWS_WRITE_HTTP_FINAL;

		fmt::dynamic_format_arg_store<fmt::format_context> Store;

		if (User->ValidCreds)
		{
			json_t* UserId = json_object_get(User->Cookie, "user_id");

			std::string QueryFmt = "select * from user where userid={userid};";

			std::string UserIdString(json_string_value(UserId));

			std::string Query = fmt::format(QueryFmt, fmt::arg("userid",UserIdString));

			std::unordered_map<std::string, std::vector<std::string>> Storage;

			SqlExecQuery(Database, Query.c_str(), (void *)&Storage);

			Store.push_back(fmt::arg("user_img", Storage["user_img"][0]));
		}
		else
		{
			Store.push_back(fmt::arg("user_img", "person-circle.svg"));
		}

		std::string Result = fmt::vformat(FileTemplate, Store);

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Result.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);

	}
	else if (!strccmp(User->Route, "/profile"))
	{
		void* FileMemory = 0;

		int32 FileSize;
		FileMemory = ReadFileToBuffer((char*)"mount/templates/profile_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		std::string Action = "<button class='login_profile_button' hx-get='/login_page' hx-target='.body_' hx-swap='innerHTML'>Login</button>"
			"<button class='register_button' hx-get='/register_page' hx-target='.body_' hx-swap='innerHTML'>Register</button>";

		Assert(FileSize < 4096);

		n = LWS_WRITE_HTTP_FINAL;

		fmt::dynamic_format_arg_store<fmt::format_context> Store;

		if (User->ValidCreds)
		{
			json_t* UserId = json_object_get(User->Cookie, "user_id");

			std::string QueryFmt = "select * from user where userid={userid};";

			std::string UserIdString(json_string_value(UserId));

			std::string Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString));

			std::unordered_map<std::string, std::vector<std::string>> Storage;

			SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

			Store.push_back(fmt::arg("user_img", Storage["user_img"][0]));
			Store.push_back(fmt::arg("username", Storage["username"][0]));
			Store.push_back(fmt::arg("direct", "/user"));
			Store.push_back(fmt::arg("action", "<button class='login_profile_button' hx-get='/logout' hx-target='.body_' hx-swap='innerHTML'>Logout</button>"));
			Store.push_back(fmt::arg("target", ".main_body"));
		}
		else
		{
			Store.push_back(fmt::arg("user_img", "person-circle.svg"));
			Store.push_back(fmt::arg("username", "Guest"));
			Store.push_back(fmt::arg("direct", "/register_page"));
			Store.push_back(fmt::arg("target", ".body_"));
			Store.push_back(fmt::arg("action", Action));
		}

		std::string Result = fmt::vformat(FileTemplate, Store);

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Result.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/user_details"))
	{
		void* FileMemory = 0;

		int32 FileSize;
		FileMemory = ReadFileToBuffer((char*)"mount/templates/user_details_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);


		Assert(FileSize < 4096);

		n = LWS_WRITE_HTTP_FINAL;

		fmt::dynamic_format_arg_store<fmt::format_context> Store;

		if (User->ValidCreds)
		{
			json_t* UserId = json_object_get(User->Cookie, "user_id");

			std::string QueryFmt = "select * from user where userid={userid};";

			std::string UserIdString(json_string_value(UserId));

			std::string Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString));

			std::unordered_map<std::string, std::vector<std::string>> Storage;

			SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

			QueryFmt = "select * from projects{userid};";
			Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString));
			std::unordered_map<std::string, std::vector<std::string>> ProjectStorage;
			SqlExecQuery(Database, Query.c_str(), (void*)&ProjectStorage);

			Store.push_back(fmt::arg("user_img", Storage["user_img"][0]));
			Store.push_back(fmt::arg("userid", Storage["userid"][0]));
			Store.push_back(fmt::arg("username", Storage["username"][0]));
			Store.push_back(fmt::arg("email", Storage["email"][0]));
			Store.push_back(fmt::arg("role", Storage["role"][0]));
			Store.push_back(fmt::arg("date", Storage["date"][0]));
			Store.push_back(fmt::arg("projects", std::to_string(ProjectStorage["id"].size())));
		}
		else
		{
			Store.push_back(fmt::arg("user_img", "person-circle.svg"));
			Store.push_back(fmt::arg("username", "Guest"));
			Store.push_back(fmt::arg("userid", "000"));
			Store.push_back(fmt::arg("email", "Guest@Guest"));
			Store.push_back(fmt::arg("role", "NULL"));
			Store.push_back(fmt::arg("projects", 0));
			Store.push_back(fmt::arg("date", "00, 00, 0000"));
		}

		std::string Result = fmt::vformat(FileTemplate, Store);

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Result.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/user_form"))
	{
		void* FileMemory = 0;

		int32 FileSize;
		FileMemory = ReadFileToBuffer((char*)"mount/templates/user_form_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);


		Assert(FileSize < 4096);

		n = LWS_WRITE_HTTP_FINAL;

		fmt::dynamic_format_arg_store<fmt::format_context> Store;

		if (User->ValidCreds)
		{
			json_t* UserId = json_object_get(User->Cookie, "user_id");

			std::string QueryFmt = "select * from user where userid={userid};";

			std::string UserIdString(json_string_value(UserId));

			std::string Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString));

			std::unordered_map<std::string, std::vector<std::string>> Storage;

			SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

			Store.push_back(fmt::arg("userid", Storage["userid"][0]));
			Store.push_back(fmt::arg("username", Storage["username"][0]));
			Store.push_back(fmt::arg("email", Storage["email"][0]));
			Store.push_back(fmt::arg("role", Storage["role"][0].c_str()));

			if (atoi(Storage["oauth"][0].c_str()))
			{
				Store.push_back(fmt::arg("status", "disabled"));
			}
			else
			{
				Store.push_back(fmt::arg("status", ""));
			}
		}
		else
		{
			Store.push_back(fmt::arg("username", "Guest"));
			Store.push_back(fmt::arg("userid", "000"));
			Store.push_back(fmt::arg("email", "Guest@Guest"));
			Store.push_back(fmt::arg("role", "NULL"));

		}

		std::string Result = fmt::vformat(FileTemplate, Store);

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Result.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/user_skills_list"))
	{
		n = LWS_WRITE_HTTP_FINAL;

		std::string TagFmt;

		if (atoi((*User->UrlArgs)["mode"].c_str()))
		{
			TagFmt = "<div class='tags {tag}_tag'>{tag_name}</div>";
		}
		else
		{
			TagFmt = "<div class='tags {tag}_tag pointer'  hx-get='/emptyuserskill?tag={tag}' hx-swap='outerHTML' hx-trigger='click''>{tag_name}</div>";
		}

		std::vector<std::string> Tags;

		std::string QueryFmt = "select * from skills{userid};";
		
		std::string UserIdString;

		if ((*User->UrlArgs)["id"].empty())
		{
			json_t* UserId = json_object_get(User->Cookie, "user_id");
			UserIdString = std::string(json_string_value(UserId));
		}
		else
		{
			UserIdString = (*User->UrlArgs)["id"];
		}

		std::string Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString));

		std::unordered_map<std::string, std::vector<std::string>> Storage;
		SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

		for (int32 Index = 0; Index < Storage["skill"].size(); ++Index)
		{
			std::string Tag = Storage["skill"][Index];
			fmt::dynamic_format_arg_store<fmt::format_context> Store;
			Store.push_back(fmt::arg("tag", Tag));
			std::transform(Tag.begin(), Tag.end(), Tag.begin(), ::toupper);
			Store.push_back(fmt::arg("tag_name", Tag));

			Tags.push_back(fmt::vformat(TagFmt, Store));
		}

		std::string Data = fmt::format(fmt::runtime("{}"), fmt::join(Tags, " "));

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), Data.c_str());


		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/usertagadd"))
	{
		std::string Tag((*User->UrlArgs)["tag"].c_str());
		n = LWS_WRITE_HTTP_FINAL;
		if (Tag.size() > 1)
		{
			std::transform(Tag.begin(), Tag.end(), Tag.begin(), ::tolower);

			std::string QueryFmt = "select * from skills{userid} where skill='{tag}';";

			json_t* UserId = json_object_get(User->Cookie, "user_id");
			std::string UserIdString(json_string_value(UserId));
			std::string Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString), fmt::arg("tag", Tag));
			std::unordered_map<std::string, std::vector<std::string>> Storage;
			SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

			if (Storage["skill"].empty())
			{

				QueryFmt = "insert into skills{userid} values('{tag}');";

				Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString), fmt::arg("tag", Tag));
				SqlExecQuery(Database, Query.c_str(), 0);

				std::string FormatString = "<div class='tags {tag}_tag pointer'  hx-get='/emptyuserskill?tag={tag}' hx-swap='outerHTML' hx-trigger='click''>{tag_name}</div>";
				std::string FormatedFileString;
				fmt::dynamic_format_arg_store<fmt::format_context> Store;

				Store.push_back(fmt::arg("tag", Tag));

				std::transform(Tag.begin(), Tag.end(), Tag.begin(), ::toupper);
				Store.push_back(fmt::arg("tag_name", Tag));

				FormatedFileString = fmt::vformat(FormatString, Store);

				p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", FormatedFileString.c_str());
			}
			else
			{
				p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", "");
			}
		}
		else
		{
			p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", "");
		}

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/emptyuserskill"))
	{
		n = LWS_WRITE_HTTP_FINAL;

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "");


		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/repo_list"))
	{

		std::string Data;
		std::string OptionFmt = "<option value='{repo_value}'>{repo_name}</option>";

		PyObject* Args = 0, * Value = 0;

		if (PyCallable_Check(GitPyRepoDataModule))
		{

			Args = PyTuple_New(1);
			Value = PyUnicode_FromStringAndSize((*User->Cookies)["Auth"].c_str(), (*User->Cookies)["Auth"].size());
			PyTuple_SetItem(Args, 0, Value);

			Value = PyObject_CallObject(GitPyRepoDataModule, Args);
		}

		if (Value)
		{
			json_error_t JsonError;
			std::string JsonString(PyUnicode_AsUTF8(Value));

			json_t* Json = json_loads(JsonString.c_str(), 0, &JsonError);

			if (Json)
			{

				json_t* Repo_Size = json_object_get(Json, "repo_size");
				int32 RepoSize = json_integer_value(Repo_Size);

				json_t* Repos = json_object_get(Json, "repos");
				
				std::vector<std::string> Options;

				Options.push_back("<option value='none'>None</option>");

				for (int32 Index = 0; Index < RepoSize; ++Index)
				{
					json_t* Object = json_array_get(Repos, Index);

					json_t* Name = json_object_get(Object, "name");
					json_t* FullName = json_object_get(Object, "full_name");

					std::string Repo_name(json_string_value(Name));
					std::string Repo_value(json_string_value(FullName));

					json_decref(Name);
					json_decref(FullName);

					std::string Option = fmt::format(OptionFmt, fmt::arg("repo_name", Repo_name), fmt::arg("repo_value", Repo_value));

					Options.push_back(Option);
				}


				Data = fmt::format(fmt::runtime("{}"), fmt::join(Options, " "));
			}

			json_decref(Json);
		}
		else
		{
			PyErr_Print();
			fprintf(stderr, "Return Error\n");
		}

		Py_DECREF(Args);
		Py_DECREF(Value);

		n = LWS_WRITE_HTTP_FINAL;

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), Data.c_str());


		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);


		return(0);
	}
	else if (!strccmp(User->Route, "/item"))
	{
		if (User->LargeData.size() < 1)
		{
			void* FileMemory = 0;

			int32 FileSize;
			FileMemory = ReadFileToBuffer((char*)"mount/templates/item_template.html", &FileSize);

			if (!FileMemory)
			{
				printf("Failed To read Profile file\n");
				return(-1);
			}

			std::string FileTemplate((char*)FileMemory);
			ReleaseFileBuffer(FileMemory);


			Assert(FileSize < 4096);

			std::string Query = "select * from projects where id={project_id};";
			Query = fmt::format(Query, fmt::arg("project_id", (*User->UrlArgs)["id"]));

			std::unordered_map<std::string, std::vector<std::string>> Storage;
			SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

			std::string Data;

			if (!Storage["id"].empty())
			{

				std::string Base64ImageData;

				const char* SqlQuery = "SELECT blob FROM imageblob WHERE key = ?";
				sqlite3_stmt* Statement;
				int32 ReturnCode;

				unsigned char* ImageData = 0;
				int32 ImageSize = 0;

				do {
					ReturnCode = sqlite3_prepare(Database, SqlQuery, -1, &Statement, 0);
					if (ReturnCode != SQLITE_OK) {
						break;
					}


					sqlite3_bind_text(Statement, 1, Storage["img"][0].c_str(), -1, SQLITE_STATIC);


					ReturnCode = sqlite3_step(Statement);
					if (ReturnCode == SQLITE_ROW) {
						ImageSize = sqlite3_column_bytes(Statement, 0);
						ImageData = (unsigned char*)malloc(ImageSize);
						memcpy(ImageData, sqlite3_column_blob(Statement, 0), ImageSize);
					}

					ReturnCode = sqlite3_finalize(Statement);
				} while (ReturnCode == SQLITE_SCHEMA);

				char* zErrMsg = 0;

				if (ReturnCode != SQLITE_OK) {
					fprintf(stderr, "SQL error: %s\n", zErrMsg);
					sqlite3_free(zErrMsg);
				}

				PyObject* Args = 0, * Value = 0;

				if (PyCallable_Check(BinaryToBase64))
				{

					Args = PyTuple_New(1);
					Value = PyBytes_FromStringAndSize((const char*)ImageData, ImageSize);
					PyTuple_SetItem(Args, 0, Value);


					Value = PyObject_CallObject(BinaryToBase64, Args);
				}



				if (Value)
				{
					std::string Base64Data(PyUnicode_AsUTF8(Value));
					Base64ImageData = "data:image/png;base64," + Base64Data;
				}
				else
				{
					Base64ImageData = "https://images.unsplash.com/photo-1576091160550-2173dba999ef?auto=format&fit=crop&w=500&q=80";
				}

				std::string Link;


				if ((*User->UrlArgs)["link"].empty() || !strccmp((*User->UrlArgs)["link"].c_str(), "view"))
				{
					Link = "/project?id={project_id}";;
				}
				else
				{
					Link = "/project_page?id={project_id}";
				}

				Link = fmt::format(Link, fmt::arg("project_id", Storage["id"][0]));

				fmt::dynamic_format_arg_store<fmt::format_context> Store;
				Store.push_back(fmt::arg("project_title", Storage["title"][0]));
				Store.push_back(fmt::arg("link", Link));
				Store.push_back(fmt::arg("project_about", Storage["about"][0]));
				Store.push_back(fmt::arg("project_tags", "To be There"));
				Store.push_back(fmt::arg("project_img", Base64ImageData));

				Data = fmt::vformat(FileTemplate, Store);
				User->LargeData = Data;
			}
		}

		std::string Data;

		if ((User->LargeData.size() - User->LargeOffset) > 15000)
		{
			Data = User->LargeData.substr(User->LargeOffset, 15000);
			User->LargeOffset += 15000;
		}
		else
		{
			int32 Size = (User->LargeData.size() - User->LargeOffset);
			Data = User->LargeData.substr(User->LargeOffset, Size);
			User->LargeOffset += Size;
		}
		n = LWS_WRITE_HTTP;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), Data.c_str());

		if ((User->LargeData.size() - User->LargeOffset) == 0)
		{
			n = LWS_WRITE_HTTP_FINAL;
		}

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (n == LWS_WRITE_HTTP_FINAL)
		{
			if (lws_http_transaction_completed(Wsi))
				return(-1);
		}
		else
		{
			lws_callback_on_writable(Wsi);
		}
		return(0);

	}
	else if (!strccmp(User->Route, "/profile_myprojects"))
	{
		void* FileMemory = 0;

		int32 FileSize;
		FileMemory = ReadFileToBuffer((char*)"mount/templates/myproject_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);


		Assert(FileSize < 4096);

		n = LWS_WRITE_HTTP_FINAL;

		json_t* UserId = json_object_get(User->Cookie, "user_id");
		std::string UserIdString(json_string_value(UserId));
		json_decref(UserId);

		std::string Query = "select * from projects{userid};";
		Query = fmt::format(Query, fmt::arg("userid", UserIdString));

		std::unordered_map<std::string, std::vector<std::string>> Storage;
		SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

		std::string Load = "";

		if (!Storage["id"].empty())
		{
			std::string Loading = "<div hx-get='/item?id={project_id}&link=manage' hx-target='.profile_myprojects' hx-swap='beforeend' hx-trigger='load'>";
			for (int32 Index = 0; Index < Storage["id"].size(); ++Index)
			{
				Load += fmt::format(Loading, fmt::arg("project_id", Storage["id"][Index]));
			}
		}

		std::string Data = fmt::format(FileTemplate, fmt::arg("load", Load));

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/project"))
	{
		if (User->LargeData.size() < 1)
		{

			json_t* UserId = json_object_get(User->Cookie, "user_id");
			std::string UserIdString(json_string_value(UserId));

			printf("project ID:%s\n", (*User->UrlArgs)["id"].c_str());

			void* FileMemory = 0;

			int32 FileSize;
			FileMemory = ReadFileToBuffer((char*)"mount/templates/project_template.html", &FileSize);

			if (!FileMemory)
			{
				printf("Failed To read Profile file\n");
				return(-1);
			}

			std::string FileTemplate((char*)FileMemory);
			ReleaseFileBuffer(FileMemory);


			Assert(FileSize < 4096);

			FileMemory = ReadFileToBuffer((char*)"mount/templates/project_code_template.html", &FileSize);

			if (!FileMemory)
			{
				printf("Failed To read Profile file\n");
				return(-1);
			}

			std::string FileCodeTemplate((char*)FileMemory);
			ReleaseFileBuffer(FileMemory);


			Assert(FileSize < 4096);

			FileMemory = ReadFileToBuffer((char*)"mount/templates/project_request_template.html", &FileSize);

			if (!FileMemory)
			{
				printf("Failed To read Profile file\n");
				return(-1);
			}

			std::string FileRequestTemplate((char*)FileMemory);
			ReleaseFileBuffer(FileMemory);


			Assert(FileSize < 4096);

			FileMemory = ReadFileToBuffer((char*)"mount/templates/project_team_template.html", &FileSize);

			if (!FileMemory)
			{
				printf("Failed To read Profile file\n");
				return(-1);
			}

			std::string FileTeamTemplate((char*)FileMemory);
			ReleaseFileBuffer(FileMemory);


			Assert(FileSize < 4096);

			FileMemory = ReadFileToBuffer((char*)"mount/templates/project_tech_template.html", &FileSize);

			if (!FileMemory)
			{
				printf("Failed To read Profile file\n");
				return(-1);
			}

			std::string FileTechTemplate((char*)FileMemory);
			ReleaseFileBuffer(FileMemory);


			Assert(FileSize < 4096);

			std::string Query = "select * from projects where id={project_id};";
			Query = fmt::format(Query, fmt::arg("project_id", (*User->UrlArgs)["id"]));

			std::unordered_map<std::string, std::vector<std::string>> Storage;
			SqlExecQuery(Database, Query.c_str(), (void*)&Storage);


			std::string Data;

			if (!Storage["id"].empty())
			{
				std::string TeamSection;
				std::string TechSection;

				std::string MembersTemplate = "<div class='team_card'>"
					"<div class='team_tag'>"
					"<img class='team_icon' src='{img_src}'>"
					"<h4>{name}</h4>"
					"</div>"
					"<h3>{role}</h3>"
					"</div>";

				std::string ProjectTechnologiesTemplate = "<div class='project_part'>"
					"<h4>{section}</h4>"
					"<hr>"
					"<div class='project_tags'>"
					"{tags}"
					"</div>"
					"</div>";

				std::string TagTemplate = "<div class='tags {tag}_tag'>{tag_name}</div>";

				json_error_t JsonError;
				json_t* Root = json_loads(Storage["team"][0].c_str(), 0, &JsonError);

				json_t* Team = json_object_get(Root, "team");

				int32 TeamIndex;
				json_t* TeamValue;

				std::string Members;

				json_array_foreach(Team, TeamIndex, TeamValue)
				{
					json_t* Role = json_object_get(TeamValue, "role");
					std::string MemberRole(json_string_value(Role));
					json_decref(Role);

					json_t* Id = json_object_get(TeamValue, "id");
					std::string MemberId(json_string_value(Id));
					json_decref(Id);

					Query = "select * from user where userid={userid};";
					Query = fmt::format(Query, fmt::arg("userid", MemberId));

					std::unordered_map<std::string, std::vector<std::string>> MemberStorage;
					SqlExecQuery(Database, Query.c_str(), (void*)&MemberStorage);

					fmt::dynamic_format_arg_store<fmt::format_context> Store;
					Store.push_back(fmt::arg("img_src", MemberStorage["user_img"][0]));
					Store.push_back(fmt::arg("name", MemberStorage["username"][0]));
					Store.push_back(fmt::arg("role", MemberRole));

					Members += fmt::vformat(MembersTemplate, Store);

				}

				json_decref(Root);

				if (Members.size() > 1)
				{
					TeamSection = fmt::format(FileTeamTemplate, fmt::arg("project_members", Members));
				}

				Root = json_loads(Storage["position"][0].c_str(), 0, &JsonError);

				const char* Key;
				json_t* TagsArray;

				std::string ProjectTechnologies;
				json_object_foreach(Root, Key, TagsArray)
				{
					std::string Tags;

					int32 TagIndex;
					json_t* TagValue;
					json_array_foreach(TagsArray, TagIndex, TagValue)
					{
						std::string Tag = json_string_value(TagValue);
						fmt::dynamic_format_arg_store<fmt::format_context> Store;
						Store.push_back(fmt::arg("tag", Tag));

						std::transform(Tag.begin(), Tag.end(), Tag.begin(), ::toupper);
						Store.push_back(fmt::arg("tag_name", Tag));

						Tags += fmt::vformat(TagTemplate, Store);
					}

					fmt::dynamic_format_arg_store<fmt::format_context> Store;
					Store.push_back(fmt::arg("section", Key));
					Store.push_back(fmt::arg("tags", Tags));

					ProjectTechnologies += fmt::vformat(ProjectTechnologiesTemplate, Store);
				}

				json_decref(Root);

				if (ProjectTechnologies.size() > 1)
				{
					TechSection = fmt::format(FileTechTemplate, fmt::arg("project_technologies", ProjectTechnologies));
				}

				Query = "select * from user where userid={userid};";
				Query = fmt::format(Query, fmt::arg("userid", Storage["userid"][0]));

				std::unordered_map<std::string, std::vector<std::string>> UserStorage;
				SqlExecQuery(Database, Query.c_str(), (void*)&UserStorage);

				std::string Base64ImageData;

				const char* SqlQuery = "SELECT blob FROM imageblob WHERE key = ?";
				sqlite3_stmt* Statement;
				int32 ReturnCode;

				unsigned char* ImageData = 0;
				int32 ImageSize = 0;

				do {
					ReturnCode = sqlite3_prepare(Database, SqlQuery, -1, &Statement, 0);
					if (ReturnCode != SQLITE_OK) {
						break;
					}


					sqlite3_bind_text(Statement, 1, Storage["img"][0].c_str(), -1, SQLITE_STATIC);


					ReturnCode = sqlite3_step(Statement);
					if (ReturnCode == SQLITE_ROW) {
						ImageSize = sqlite3_column_bytes(Statement, 0);
						ImageData = (unsigned char*)malloc(ImageSize);
						memcpy(ImageData, sqlite3_column_blob(Statement, 0), ImageSize);
					}

					ReturnCode = sqlite3_finalize(Statement);
				} while (ReturnCode == SQLITE_SCHEMA);

				char* zErrMsg = 0;

				if (ReturnCode != SQLITE_OK) {
					fprintf(stderr, "SQL error: %s\n", zErrMsg);
					sqlite3_free(zErrMsg);
				}

				PyObject* Args = 0, * Value = 0;

				if (PyCallable_Check(BinaryToBase64))
				{

					Args = PyTuple_New(1);
					Value = PyBytes_FromStringAndSize((const char*)ImageData, ImageSize);
					PyTuple_SetItem(Args, 0, Value);


					Value = PyObject_CallObject(BinaryToBase64, Args);
				}



				if (Value)
				{
					std::string Base64Data(PyUnicode_AsUTF8(Value));
					Base64ImageData = "data:image/png;base64," + Base64Data;
				}
				else
				{
					Base64ImageData = "https://images.unsplash.com/photo-1576091160550-2173dba999ef?auto=format&fit=crop&w=500&q=80";
				}

				std::string Code;

				if (!strccmp(Storage["code"][0].c_str(), "none"))
				{
					Code = "";
				}
				else
				{
					Code = fmt::format(FileCodeTemplate, fmt::arg("project_path", Storage["code"][0]));
				}

				std::string Request;
				if (User->ValidCreds)
				{
					Request = fmt::format(FileRequestTemplate, fmt::arg("project_id", (*User->UrlArgs)["id"]), 
						fmt::arg("user_id", UserIdString));
				}

				fmt::dynamic_format_arg_store<fmt::format_context> Store;
				Store.push_back(fmt::arg("project_title", Storage["title"][0]));
				Store.push_back(fmt::arg("project_body", Storage["description"][0]));
				Store.push_back(fmt::arg("project_about", Storage["about"][0]));
				Store.push_back(fmt::arg("project_timestamp", Storage["timestamp"][0]));
				Store.push_back(fmt::arg("project_img", Base64ImageData));
				Store.push_back(fmt::arg("project_team", TeamSection));
				Store.push_back(fmt::arg("project_tech", TechSection));
				Store.push_back(fmt::arg("project_code", Code));
				Store.push_back(fmt::arg("project_request", Request));
				Store.push_back(fmt::arg("user_username", UserStorage["username"][0]));
				Store.push_back(fmt::arg("user_img", UserStorage["user_img"][0]));
				Store.push_back(fmt::arg("userid", UserStorage["userid"][0]));

				Data = fmt::vformat(FileTemplate, Store);

				User->LargeData = Data;
			}
		}


		std::string Data;

		if ((User->LargeData.size() - User->LargeOffset) > 15000)
		{
			Data = User->LargeData.substr(User->LargeOffset, 15000);
			User->LargeOffset += 15000;
		}
		else
		{
			int32 Size = (User->LargeData.size() - User->LargeOffset);
			Data = User->LargeData.substr(User->LargeOffset, Size);
			User->LargeOffset += Size;
		}
		n = LWS_WRITE_HTTP;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), Data.c_str());

		if ((User->LargeData.size() - User->LargeOffset) == 0)
		{
			n = LWS_WRITE_HTTP_FINAL;
		}

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (n == LWS_WRITE_HTTP_FINAL)
		{
			if (lws_http_transaction_completed(Wsi))
				return(-1);
		}
		else
		{
			lws_callback_on_writable(Wsi);
		}

		return(0);
	}
	else if (!strccmp(User->Route, "/project/popular"))
	{
		printf("Row:%s\n", (*User->UrlArgs)["row"].c_str());

		void* FileMemory = 0;

		int32 FileSize;
		FileMemory = ReadFileToBuffer((char*)"mount/templates/popular_item_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		n = LWS_WRITE_HTTP_FINAL;

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);


		Assert(FileSize < 4096);

		int32 ColumnSize = 3;

		std::string PopularColumnString;

		for (int32 ColumnIndex = 0; ColumnIndex < ColumnSize; ++ColumnIndex)
		{
			fmt::dynamic_format_arg_store<fmt::format_context> Store;
			Store.push_back(fmt::arg("src", "https://images.unsplash.com/photo-1576091160550-2173dba999ef?auto=format&fit=crop&w=500&q=80"));
			Store.push_back(fmt::arg("title", "AI for Healthcare"));
			Store.push_back(fmt::arg("about", "Use machine learning to analyze medical data, enhancing diagnostic accuracy and efficiency for healthcare professionals."));

			PopularColumnString += fmt::vformat(FileTemplate, Store);
		}


		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", PopularColumnString.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/roleadd"))
	{
		void* FileMemory = 0;

		int32 FileSize;
		
		FileMemory = ReadFileToBuffer((char*)"mount/templates/role_fieldset_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		n = LWS_WRITE_HTTP_FINAL;

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		std::string FormatedFileString;
		fmt::dynamic_format_arg_store<fmt::format_context> Store;

		Store.push_back(fmt::arg("role", (*User->UrlArgs)["role"].c_str()));

		FormatedFileString = fmt::vformat(FileTemplate, Store);

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", FormatedFileString.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/roleaddview"))
	{
		void* FileMemory = 0;

		int32 FileSize;

		FileMemory = ReadFileToBuffer((char*)"mount/templates/role_fieldset_view_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		n = LWS_WRITE_HTTP_FINAL;

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		std::string FormatedFileString;
		std::string ValueFmt = "\"role\": \"{role}\"";
		fmt::dynamic_format_arg_store<fmt::format_context> Store;

		Store.push_back(fmt::arg("role", (*User->UrlArgs)["role"].c_str()));

		ValueFmt = fmt::vformat(ValueFmt, Store);

		printf("ValueFmt: %s\n", ValueFmt.c_str());

		Store.push_back(fmt::arg("value", ValueFmt));

		FormatedFileString = fmt::vformat(FileTemplate, Store);

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", FormatedFileString.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/roletagadd"))
	{

		std::string Tag((*User->UrlArgs)["tag"].c_str());
		std::transform(Tag.begin(), Tag.end(), Tag.begin(), ::tolower);

		n = LWS_WRITE_HTTP_FINAL;

		std::string FormatString = "<div class='tags {tag}_tag pointer'  hx-get='/empty' hx-swap='outerHTML' hx-trigger='click'>{tag_name}</div>";
		std::string FormatedFileString;
		fmt::dynamic_format_arg_store<fmt::format_context> Store;

		Store.push_back(fmt::arg("tag", Tag));

		std::transform(Tag.begin(), Tag.end(), Tag.begin(), ::toupper);
		Store.push_back(fmt::arg("tag_name", Tag));

		FormatedFileString = fmt::vformat(FormatString, Store);

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", FormatedFileString.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/addcoverrole"))
	{

		n = LWS_WRITE_HTTP_FINAL;

		std::string FormatString = "<div class='cover_tech_part {role}_cover'>"
			"<div class='cover_tech_title'>{role}</div>"
			"<div class='cover_tags'>"
			"<div class='cover_tag cover_tagg'>TAG</div>"
			"<div class='cover_tag cover_tagr'>TAG</div>"
			"<div class='cover_tag cover_tago'>TAG</div>"
			"</div>"
			"</div>";

		std::string FormatedFileString;
		fmt::dynamic_format_arg_store<fmt::format_context> Store;

		Store.push_back(fmt::arg("role", (*User->UrlArgs)["role"].c_str()));

		FormatedFileString = fmt::vformat(FormatString, Store);

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", FormatedFileString.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/roleupdate"))
	{
		n = LWS_WRITE_HTTP_FINAL;

		std::string Role = (*User->UrlArgs)["role"];
		std::string JsonData = (*User->UrlArgs)["data"];

		json_error_t JsonError;
		json_t* Json = json_loads(JsonData.c_str(), 0, &JsonError);

		json_t* JsonSize = json_object_get(Json, "size");

		int32 Size = json_integer_value(JsonSize);

		json_t* Value = json_string(Role.c_str());

		json_t* Values = json_object_get(Json, "values");

		json_array_append(Values, Value);

		json_integer_set(JsonSize, Size + 1);

		char* Buffer;

		int32 BufferSize = json_dumpb(Json, 0, 0, 0);

		Buffer = new char[BufferSize];

		json_dumpb(Json, Buffer, BufferSize, 0);

		std::string Result;
		
		Result.replace(Result.begin(), Result.end(), Buffer, BufferSize);

		delete[] Buffer;

		json_decref(Json);

		std::string ResponseFmt = "<input type='hidden' class='hidden' name='data' value='{result}'>";

		std::string Response = fmt::format(ResponseFmt, fmt::arg("result", Result));

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Response.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/rolerupdate"))
	{
		n = LWS_WRITE_HTTP_FINAL;

		std::string Role = (*User->UrlArgs)["role"];
		std::string JsonData = (*User->UrlArgs)["data"];

		json_error_t JsonError;
		json_t* Json = json_loads(JsonData.c_str(), 0, &JsonError);

		json_t* JsonSize = json_object_get(Json, "size");

		int32 Size = json_integer_value(JsonSize);

		json_t* Values = json_object_get(Json, "values");

		int32 RemoveIndex = -1;

		for (int32 ValueIndex = 0; ValueIndex < Size; ++ValueIndex)
		{
			json_t* Value = json_array_get(Values, ValueIndex);

			std::string ValueString(json_string_value(Value));

			std::transform(Role.begin(), Role.end(), Role.begin(), ::tolower);
			std::transform(ValueString.begin(), ValueString.end(), ValueString.begin(), ::tolower);

			if (!ValueString.compare(Role.c_str()))
			{
				RemoveIndex = ValueIndex;
			}

			json_decref(Value);
		}

		if (RemoveIndex >= 0)
		{
			json_array_remove(Values, RemoveIndex);
			json_integer_set(JsonSize, Size - 1);
		}

		char* Buffer;

		int32 BufferSize = json_dumpb(Json, 0, 0, 0);

		Buffer = new char[BufferSize];

		json_dumpb(Json, Buffer, BufferSize, 0);

		std::string Result;

		Result.replace(Result.begin(), Result.end(), Buffer, BufferSize);

		delete[] Buffer;

		json_decref(Json);

		std::string ResponseFmt = "<input type='hidden' class='hidden' name='data' value='{result}'>";

		std::string Response = fmt::format(ResponseFmt, fmt::arg("result", Result));

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Response.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/code_tree"))
	{
		n = LWS_WRITE_HTTP_FINAL;

		PyObject* Args = 0, * Value = 0;

		if (PyCallable_Check(GitPyRepoTreeModule))
		{

			Args = PyTuple_New(1);
			Value = PyUnicode_FromStringAndSize((*User->UrlArgs)["path"].c_str(), (*User->UrlArgs)["path"].size());
			PyTuple_SetItem(Args, 0, Value);


			Value = PyObject_CallObject(GitPyRepoTreeModule, Args);
		}

		std::string Data;

		std::string FileTemplate = "<li class='file'  lang-data='{file_ext}' target-data='#code-output' onclick='HighLightCode(event);' path-data='/file_content?path={url}' data-lang='{file_ext}'>{name}</li>";
		std::string DirTemplate = "<li class='folder' target-data='.{name}_li' path-data='/code_tree?path={url}' onclick='SetTree(event);'>{name}<ul class='{name}_li'></ul></li>";

		if (Value)
		{
			std::string TreeJson(PyUnicode_AsUTF8(Value));

			json_error_t Error;
			json_t* Root = json_loads(TreeJson.c_str(), 0, &Error);
			if (Root)
			{
				int32 TreeIndex;
				json_t* TreeValue;

				std::string Files;
				std::string Dirs;

				json_array_foreach(Root, TreeIndex, TreeValue)
				{
					json_t* Name = json_object_get(TreeValue, "name");
					json_t* Type = json_object_get(TreeValue, "type");
					json_t* Url = json_object_get(TreeValue, "url");

					std::string name(json_string_value(Name));
					json_decref(Name);
					std::string type(json_string_value(Type));
					json_decref(Type);
					std::string url(json_string_value(Url));
					json_decref(Url);

					if (!strccmp(type.c_str(), "file"))
					{
						size_t ExtIndex = name.find_last_of('.', name.size());
						std::string StripName = name.substr(0, ExtIndex);
						std::string Extenstion = name.substr(ExtIndex+1);

						Files += fmt::format(FileTemplate, fmt::arg("name", name), 
							                              fmt::arg("file_ext",Extenstion), 
							                              fmt::arg("url", url));
					}
					else if (!strccmp(type.c_str(), "dir"))
					{

						Dirs += fmt::format(DirTemplate, fmt::arg("name", name), 
							                              fmt::arg("url", url));
					}

				}

				Data = Dirs + Files;
			}
			else
			{
				printf("json error on line %d: %s\n", Error.line, Error.text);
			}
		}
		else
		{

		}

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);

	}
	else if (!strccmp(User->Route, "/file_content"))
	{
		n = LWS_WRITE_HTTP_FINAL;

		PyObject* Args = 0, * Value = 0;

		if (PyCallable_Check(GitPyFileContent))
		{

			Args = PyTuple_New(1);
			Value = PyUnicode_FromStringAndSize((*User->UrlArgs)["path"].c_str(), (*User->UrlArgs)["path"].size());
			PyTuple_SetItem(Args, 0, Value);


			Value = PyObject_CallObject(GitPyFileContent, Args);
		}

		std::string Data(PyUnicode_AsUTF8(Value));

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/profile_show"))
	{
		std::string UserId = (*User->UrlArgs)["id"];
		std::string ViewType = (*User->UrlArgs)["type"];

		void* FileMemory = 0;

		int32 FileSize;

		FileMemory = ReadFileToBuffer((char*)"mount/templates/profile_show_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		n = LWS_WRITE_HTTP_FINAL;

		std::string Request = "<button class='show_action_btn no_style_btn' hx-get='/user_request?requestid={request}'"
			"hx-target = '.user_show_body' hx-swap='innerHTML'>Request</button>";

		std::string Block = "<button class='show_action_btn no_style_btn' hx-get='/user_block?id={userid}'"
			"hx-target='.user_show_body' hx-swap='innerHTML'>Block</button>";

		std::string Message = "<button class='show_action_btn no_style_btn' hx-get='/user_message?id={userid}'"
			"hx-target='.user_show_body' hx - swap = 'innerHTML'>Message</button>";

		std::string Skill = "<button class='show_action_btn no_style_btn' hx-get='/user_skills?id={userid}'"
			"hx-target='.user_show_body' hx-swap='innerHTML'>Skills</button>";

		json_t* LiveUserId = json_object_get(User->Cookie, "user_id");
		std::string LiveUserIdString(json_string_value(LiveUserId));
		json_decref(LiveUserId);

		std::string Data;

		if (UserId.empty())
		{
			UserId = LiveUserIdString;
		}

		std::string Query = "select * from user where userid={userid};";
		Query = fmt::format(Query, fmt::arg("userid", UserId));

		std::unordered_map<std::string, std::vector<std::string>> UserStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&UserStorage);

		if (!strccmp(UserId.c_str(), LiveUserIdString.c_str()))
		{
			std::string Action = "<div hx-get='/user_skills?id={userid}' hx-target='.user_show_body' hx-swap='innerHTML' hx-trigger='load'></div>";

			Action = fmt::format(Action, fmt::arg("userid", UserId));

			Data = fmt::format(FileTemplate, fmt::arg("username", UserStorage["username"][0]),
				fmt::arg("role", UserStorage["role"][0]),
				fmt::arg("request", ""),
				fmt::arg("message", ""),
				fmt::arg("block", ""),
				fmt::arg("skill", ""),
				fmt::arg("action", Action),
				fmt::arg("userimg", UserStorage["user_img"][0]));
		}
		else
		{

			if (!strccmp(ViewType.c_str(), "request"))
			{
				std::string RequestId = (*User->UrlArgs)["requestid"];
				Request = fmt::format(Request, fmt::arg("request", RequestId));
			}
			else if (!strccmp(ViewType.c_str(), "view"))
			{
				Request = "";
			}

			Block = fmt::format(Block, fmt::arg("userid", UserId));
			Message = fmt::format(Message, fmt::arg("userid", UserId));
			Skill = fmt::format(Skill, fmt::arg("userid", UserId));

			std::string Action = "<div hx-get='/user_skills?id={userid}' hx-target='.user_show_body' hx-swap='innerHTML' hx-trigger='load'></div>";

			Action = fmt::format(Action, fmt::arg("userid", UserId));

			Data = fmt::format(FileTemplate, fmt::arg("username", UserStorage["username"][0]),
				fmt::arg("role", UserStorage["role"][0]),
				fmt::arg("request", Request),
				fmt::arg("block", Block),
				fmt::arg("message", Message),
				fmt::arg("action", Action),
				fmt::arg("skill", Skill),
				fmt::arg("userimg", UserStorage["user_img"][0]));
		}

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	
	}
	else if (!strccmp(User->Route, "/user_skills"))
	{
		std::string UserId = (*User->UrlArgs)["id"];

		void* FileMemory = 0;

		int32 FileSize;

		FileMemory = ReadFileToBuffer((char*)"mount/templates/user_skills_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		n = LWS_WRITE_HTTP_FINAL;

		std::string Data = fmt::format(FileTemplate, fmt::arg("userid", UserId));

		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/projects"))
	{

		void* FileMemory = 0;

		int32 FileSize;

		FileMemory = ReadFileToBuffer((char*)"mount/templates/projects_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", FileTemplate.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/search_project"))
	{

		if (User->LargeData.size() < 1)
		{

			std::vector<std::string> ProjectsIds;

			for (int32 Index = 0; Index < RegexProjects.size(); ++Index)
			{
				if (!(*User->UrlArgs)["search"].empty())
				{
					std::string Pattern = ".*{search}.*";
					Pattern = fmt::format(Pattern, fmt::arg("search", (*User->UrlArgs)["search"]));

					std::regex RegexPattern(Pattern);

					if (!(std::regex_match(RegexProjects[Index].Title, RegexPattern) || !strcmp(RegexProjects[Index].Title.c_str(), (*User->UrlArgs)["search"].c_str())))
					{
						break;
					}
				}

				if (!(*User->UrlArgs)["projects"].empty())
				{

					int32 ProjectType = atoi((*User->UrlArgs)["projects"].c_str());

					if (!ProjectType)
					{
						json_t* UserId = json_object_get(User->Cookie, "user_id");
						std::string UserIdString(json_string_value(UserId));
						if (strccmp(RegexProjects[Index].UserId.c_str(), UserIdString.c_str()))
						{
							break;
						}

					}
				}

				if (!(*User->UrlArgs)["status"].empty())
				{
					if (RegexProjects[Index].Status != atoi((*User->UrlArgs)["status"].c_str()))
					{
						break;
					}
				}

				if ((*User->UrlArgs)["html"].size() == 1)
				{

					std::regex RegexPattern(".*html.*");

					if (!(std::regex_match(RegexProjects[Index].Title, RegexPattern)))
					{
						break;
					}
				}

				if ((*User->UrlArgs)["css"].size() == 1)
				{

					std::regex RegexPattern(".*css.*");

					if (!(std::regex_match(RegexProjects[Index].Title, RegexPattern)))
					{
						break;
					}
				}

				if ((*User->UrlArgs)["js"].size() == 1)
				{

					std::regex RegexPattern(".*js.*");

					if (!(std::regex_match(RegexProjects[Index].Title, RegexPattern)))
					{
						break;
					}
				}


				if ((*User->UrlArgs)["react"].size() == 1)
				{

					std::regex RegexPattern(".*react.*");

					if (!(std::regex_match(RegexProjects[Index].Title, RegexPattern)))
					{
						break;
					}
				}


				ProjectsIds.push_back(RegexProjects[Index].Id);
			}

			void* FileMemory = 0;

			int32 FileSize;
			FileMemory = ReadFileToBuffer((char*)"mount/templates/item_template.html", &FileSize);

			if (!FileMemory)
			{
				printf("Failed To read Profile file\n");
				return(-1);
			}

			std::string FileTemplate((char*)FileMemory);
			ReleaseFileBuffer(FileMemory);


			Assert(FileSize < 4096);

			for (int32 Index = 0; Index < ProjectsIds.size(); ++Index)
			{
				std::string Query = "select * from projects where id={project_id};";
				Query = fmt::format(Query, fmt::arg("project_id", ProjectsIds[Index]));

				std::unordered_map<std::string, std::vector<std::string>> Storage;
				SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

				std::string Data;

				if (!Storage["id"].empty())
				{

					std::string Base64ImageData;

					const char* SqlQuery = "SELECT blob FROM imageblob WHERE key = ?";
					sqlite3_stmt* Statement;
					int32 ReturnCode;

					unsigned char* ImageData = 0;
					int32 ImageSize = 0;

					do {
						ReturnCode = sqlite3_prepare(Database, SqlQuery, -1, &Statement, 0);
						if (ReturnCode != SQLITE_OK) {
							break;
						}


						sqlite3_bind_text(Statement, 1, Storage["img"][0].c_str(), -1, SQLITE_STATIC);


						ReturnCode = sqlite3_step(Statement);
						if (ReturnCode == SQLITE_ROW) {
							ImageSize = sqlite3_column_bytes(Statement, 0);
							ImageData = (unsigned char*)malloc(ImageSize);
							memcpy(ImageData, sqlite3_column_blob(Statement, 0), ImageSize);
						}

						ReturnCode = sqlite3_finalize(Statement);
					} while (ReturnCode == SQLITE_SCHEMA);

					char* zErrMsg = 0;

					if (ReturnCode != SQLITE_OK) {
						fprintf(stderr, "SQL error: %s\n", zErrMsg);
						sqlite3_free(zErrMsg);
					}

					PyObject* Args = 0, * Value = 0;

					if (PyCallable_Check(BinaryToBase64))
					{

						Args = PyTuple_New(1);
						Value = PyBytes_FromStringAndSize((const char*)ImageData, ImageSize);
						PyTuple_SetItem(Args, 0, Value);


						Value = PyObject_CallObject(BinaryToBase64, Args);
					}



					if (Value)
					{
						std::string Base64Data(PyUnicode_AsUTF8(Value));
						Base64ImageData = "data:image/png;base64," + Base64Data;
					}
					else
					{
						Base64ImageData = "https://images.unsplash.com/photo-1576091160550-2173dba999ef?auto=format&fit=crop&w=500&q=80";
					}

					std::string Link;

					
					Link = "/project?id={project_id}";;

					Link = fmt::format(Link, fmt::arg("project_id", Storage["id"][0]));

					fmt::dynamic_format_arg_store<fmt::format_context> Store;
					Store.push_back(fmt::arg("project_title", Storage["title"][0]));
					Store.push_back(fmt::arg("link", Link));
					Store.push_back(fmt::arg("project_about", Storage["about"][0]));
					Store.push_back(fmt::arg("project_tags", "To be There"));
					Store.push_back(fmt::arg("project_img", Base64ImageData));

					Data = fmt::vformat(FileTemplate, Store);
					User->LargeData += Data;
				}
			}
		}

		std::string Data;

		if ((User->LargeData.size() - User->LargeOffset) > 15000)
		{
			Data = User->LargeData.substr(User->LargeOffset, 15000);
			User->LargeOffset += 15000;
		}
		else
		{
			int32 Size = (User->LargeData.size() - User->LargeOffset);
			Data = User->LargeData.substr(User->LargeOffset, Size);
			User->LargeOffset += Size;
		}
		n = LWS_WRITE_HTTP;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), Data.c_str());

		if ((User->LargeData.size() - User->LargeOffset) == 0)
		{
			n = LWS_WRITE_HTTP_FINAL;
		}

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (n == LWS_WRITE_HTTP_FINAL)
		{
			if (lws_http_transaction_completed(Wsi))
				return(-1);
		}
		else
		{
			lws_callback_on_writable(Wsi);
		}
		return(0);
	}
	else if (!strccmp(User->Route, "/project_page"))
	{
		void* FileMemory = 0;

			int32 FileSize;

			FileMemory = ReadFileToBuffer((char*)"mount/templates/project_manage_page_template.html", &FileSize);

			if (!FileMemory)
			{
				printf("Failed To read Profile file\n");
					return(-1);
			}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		std::string Query = "select * from projects where id={project_id};";
		Query = fmt::format(Query, fmt::arg("project_id", (*User->UrlArgs)["id"]));

		std::unordered_map<std::string, std::vector<std::string>> Storage;
		SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

		std::string Data;


		std::string Status;

		int32 StatusCode = atoi(Storage["status"][0].c_str());

		if (StatusCode == 0)
		{
			Status = "Ongoing";
		}
		else if (StatusCode == 1)
		{
			Status = "Abandoned";
		}
		else if (StatusCode == 2)
		{
			Status = "Completed";
		}

		std::string Visiblility;

		int32 VisiblilityCode = atoi(Storage["visibility"][0].c_str());

		if (VisiblilityCode == 0)
		{
			Visiblility = "Public";
		}
		else if (VisiblilityCode == 1)
		{
			Visiblility = "Restricted";
		}
		else if (VisiblilityCode == 2)
		{
			Visiblility = "Private";
		}

		std::string Completion = Storage["completion"][0];

		fmt::dynamic_format_arg_store<fmt::format_context> Store;
		Store.push_back(fmt::arg("project_title", Storage["title"][0]));
		Store.push_back(fmt::arg("project_about", Storage["about"][0]));
		Store.push_back(fmt::arg("project_id", (*User->UrlArgs)["id"]));
		Store.push_back(fmt::arg("project_status", Status));
		Store.push_back(fmt::arg("project_visibility", Visiblility));
		Store.push_back(fmt::arg("project_completion", Completion));

		Data = fmt::vformat(FileTemplate, Store);

		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/member"))
	{

		void* FileMemory = 0;

		int32 FileSize;

		FileMemory = ReadFileToBuffer((char*)"mount/templates/project_members_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		FileMemory = ReadFileToBuffer((char*)"mount/templates/member_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string MemberTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		std::string Query = "select * from projects where id={project_id};";
		Query = fmt::format(Query, fmt::arg("project_id", (*User->UrlArgs)["id"]));

		std::unordered_map<std::string, std::vector<std::string>> Storage;
		SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

		std::string Data;

		json_error_t JsonError;
		json_t* Root = json_loads(Storage["team"][0].c_str(), 0, &JsonError);

		json_t* Team = json_object_get(Root, "team");

		int32 TeamIndex;
		json_t* TeamValue;

		std::string Members;

		json_array_foreach(Team, TeamIndex, TeamValue)
		{
			
			json_t* Role = json_object_get(TeamValue, "role");
			std::string MemberRole(json_string_value(Role));
			json_decref(Role);


			json_t* Id = json_object_get(TeamValue, "id");
			std::string MemberId(json_string_value(Id));
			json_decref(Id);


			json_t* Complete = json_object_get(TeamValue, "completion");
			std::string Completion(json_string_value(Complete));
			json_decref(Complete);

			json_t* Stamp = json_object_get(TeamValue, "timestamp");
			std::string Timestamp(json_string_value(Stamp));
			json_decref(Stamp);


			Query = "select * from user where userid={userid};";
			Query = fmt::format(Query, fmt::arg("userid", MemberId));

			std::unordered_map<std::string, std::vector<std::string>> MemberStorage;
			SqlExecQuery(Database, Query.c_str(), (void*)&MemberStorage);

	
			fmt::dynamic_format_arg_store<fmt::format_context> Store;
			Store.push_back(fmt::arg("user_img", MemberStorage["user_img"][0]));
			Store.push_back(fmt::arg("username", MemberStorage["username"][0]));
			Store.push_back(fmt::arg("role", MemberRole));
			Store.push_back(fmt::arg("completion", Completion));
			Store.push_back(fmt::arg("timestamp", Timestamp));
			Store.push_back(fmt::arg("userid", MemberId));
			Store.push_back(fmt::arg("projectid", (*User->UrlArgs)["id"]));

			Members += fmt::vformat(MemberTemplate, Store);

		}

		json_decref(Root);

		

		Data = fmt::format(FileTemplate, fmt::arg("members", Members));

		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/notification"))
	{
		json_t* UserId = json_object_get(User->Cookie, "user_id");
		std::string QueryFmt = "select * from user where userid={userid};";
		std::string UserIdString(json_string_value(UserId));

		void* FileMemory = 0;

		int32 FileSize;

		FileMemory = ReadFileToBuffer((char*)"mount/templates/notification_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		FileMemory = ReadFileToBuffer((char*)"mount/templates/notification_invite_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string InviteTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		FileMemory = ReadFileToBuffer((char*)"mount/templates/notification_status_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string StatusTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		Assert(FileSize < 4096);

		std::string Query = "select * from notifications{userid};";
		Query = fmt::format(Query, fmt::arg("userid", UserIdString));

		std::unordered_map<std::string, std::vector<std::string>> NotificationStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&NotificationStorage);

		std::string Data;
		std::string Notifications;

		for (int32 Index = 0; Index < NotificationStorage["id"].size(); ++Index)
		{
			if (!strccmp("invites", NotificationStorage["type"][Index].c_str()))
			{
				Query = "select * from invites{userid} where id={refid};";
				Query = fmt::format(Query, fmt::arg("userid", UserIdString), fmt::arg("refid", NotificationStorage["refid"][Index]));

				std::unordered_map<std::string, std::vector<std::string>> InviteStorage;
				SqlExecQuery(Database, Query.c_str(), (void*)&InviteStorage);

				Query = "select * from projects where id={projectid};";
				Query = fmt::format(Query, fmt::arg("projectid", InviteStorage["projectid"][0]));

				std::unordered_map<std::string, std::vector<std::string>> ProjectStorage;
				SqlExecQuery(Database, Query.c_str(), (void*)&ProjectStorage);

				Query = "select * from user where userid={userid};";
				Query = fmt::format(Query, fmt::arg("userid", ProjectStorage["userid"][0]));

				std::unordered_map<std::string, std::vector<std::string>> UserStorage;
				SqlExecQuery(Database, Query.c_str(), (void*)&UserStorage);

				Notifications += fmt::format(InviteTemplate, fmt::arg("user_img", UserStorage["user_img"][0]), fmt::arg("username", UserStorage["username"][0]), fmt::arg("role", InviteStorage["role"][0]),
					fmt::arg("inviteid", InviteStorage["id"][0]));
			}
			else if (!strccmp("status", NotificationStorage["type"][Index].c_str()))
			{
				Query = "select * from requests{userid} where id={refid};";
				Query = fmt::format(Query, fmt::arg("userid", UserIdString), fmt::arg("refid", NotificationStorage["refid"][Index]));

				std::unordered_map<std::string, std::vector<std::string>> RequestStorage;
				SqlExecQuery(Database, Query.c_str(), (void*)&RequestStorage);

				Query = "select * from user where userid={userid};";
				Query = fmt::format(Query, fmt::arg("userid", RequestStorage["userid"][0]));

				std::unordered_map<std::string, std::vector<std::string>> UserStorage;
				SqlExecQuery(Database, Query.c_str(), (void*)&UserStorage);

				Notifications += fmt::format(StatusTemplate, fmt::arg("user_img", UserStorage["user_img"][0]), fmt::arg("username", UserStorage["username"][0]), fmt::arg("role", RequestStorage["role"][0]),
					fmt::arg("status_name", RequestStorage["status"][0]), fmt::arg("project_title", RequestStorage["title"][0]));
			}
		}

		Data = fmt::format(FileTemplate, fmt::arg("notifications", Notifications));

		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/invite_page"))
	{
		json_t* UserId = json_object_get(User->Cookie, "user_id");
		std::string QueryFmt = "select * from user where userid={userid};";
		std::string UserIdString(json_string_value(UserId));

		void* FileMemory = 0;

		int32 FileSize;

		FileMemory = ReadFileToBuffer((char*)"mount/templates/invite_page_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		std::string Query = "select * from invites{userid} where id={id};";
		Query = fmt::format(Query, fmt::arg("userid", UserIdString), fmt::arg("id", (*User->UrlArgs)["id"]));

		std::unordered_map<std::string, std::vector<std::string>> InviteStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&InviteStorage);

		Query = "select * from projects where id={projectid};";
		Query = fmt::format(Query, fmt::arg("projectid", InviteStorage["projectid"][0]));

		std::unordered_map<std::string, std::vector<std::string>> ProjectStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&ProjectStorage);

		std::string Data = fmt::format(FileTemplate, fmt::arg("project_title", ProjectStorage["title"][0]), fmt::arg("role", InviteStorage["role"][0]),
			fmt::arg("description", InviteStorage["description"][0]), fmt::arg("inviteid", InviteStorage["id"][0]));

		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/action_invite"))
	{
		json_t* UserId = json_object_get(User->Cookie, "user_id");
		std::string QueryFmt = "select * from user where userid={userid};";
		std::string UserIdString(json_string_value(UserId));

		std::string Response = (*User->UrlArgs)["response"];
		std::string InviteId = (*User->UrlArgs)["id"];

		std::string Query = "select * from invites{userid} where id={id};";
		Query = fmt::format(Query, fmt::arg("userid", UserIdString), fmt::arg("id", InviteId));

		std::unordered_map<std::string, std::vector<std::string>> InviteStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&InviteStorage);

		Query = "insert into projectnotifications{projectid} (userid, response, role) values({userid}, '{response}', '{role}');";
		Query = fmt::format(Query, fmt::arg("userid", UserIdString),
			fmt::arg("projectid", InviteStorage["projectid"][0]), fmt::arg("response", Response), 
			fmt::arg("role", InviteStorage["role"][0]));

		SqlExecQuery(Database, Query.c_str(), 0);

		Query = "select * from projects where id={projectid};";
		Query = fmt::format(Query, fmt::arg("projectid", InviteStorage["projectid"][0]));

		std::unordered_map<std::string, std::vector<std::string>> ProjectStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&ProjectStorage);


		if (!strccmp(Response.c_str(), "Accepted"))
		{

			json_error_t JsonError;
			json_t* Root = json_loads(ProjectStorage["team"][0].c_str(), 0, &JsonError);

			json_t* Team = json_object_get(Root, "team");

			json_t* Obj = json_object();

			json_t* NewId = json_string(UserIdString.c_str());

			json_object_set_new(Obj, "id", NewId);

			json_t* NewRole = json_string(InviteStorage["role"][0].c_str());

			json_object_set_new(Obj, "role", NewRole);

			json_t* NewPer = json_string("0");

			json_object_set_new(Obj, "completion", NewPer);

			auto CurrentTime = std::chrono::system_clock::now();
			auto TimeNow = std::chrono::system_clock::to_time_t(CurrentTime);
			std::tm* LocalTime = std::localtime(&TimeNow);
			std::ostringstream Stream;
			Stream << std::put_time(LocalTime, "%d, %m, %Y");

			std::string Time = Stream.str();

			json_t* NewTimestamp = json_string(Time.c_str());

			json_object_set_new(Obj, "timestamp", NewTimestamp);

			json_array_append(Team, Obj);

			const char* json = json_dumps(Root, 0);

			std::string Result(json);
			

			json_decref(Root);

			std::string UpdatedTeam = Result;

			printf("New team:%s\n", UpdatedTeam.c_str());

			Query = "update projects set team='{update}' where id={projectid};";
			Query = fmt::format(Query, fmt::arg("update", UpdatedTeam) , fmt::arg("projectid", InviteStorage["projectid"][0]));
			SqlExecQuery(Database, Query.c_str(), (void*)&ProjectStorage);

		}
		Query = "delete from invites{userid} where id={id};";
		Query = fmt::format(Query, fmt::arg("userid", UserIdString),
			fmt::arg("id", InviteId));

		SqlExecQuery(Database, Query.c_str(), 0);

		Query = "delete from notifications{userid} where refid={id};";
		Query = fmt::format(Query, fmt::arg("userid", UserIdString),
			fmt::arg("id", InviteId));

		SqlExecQuery(Database, Query.c_str(), 0);


		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", "");

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/member_notification"))
	{
		void* FileMemory = 0;

		int32 FileSize;

		FileMemory = ReadFileToBuffer((char*)"mount/templates/project_notification_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string FileTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);


		FileMemory = ReadFileToBuffer((char*)"mount/templates/member_notification_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string NotificationTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		std::string ProjectId = (*User->UrlArgs)["id"];

		std::string Query = "select * from projectnotifications{projectid};";
		Query = fmt::format(Query, fmt::arg("projectid", ProjectId));

		SqlExecQuery(Database, Query.c_str(), 0);

		std::unordered_map<std::string, std::vector<std::string>> NotificationStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&NotificationStorage);

		std::string Notifications;

	
		for (int32 Index = 0; Index < NotificationStorage["id"].size(); ++Index)
		{
			Query = "select * from user where userid={userid};";
			Query = fmt::format(Query, fmt::arg("userid", NotificationStorage["userid"][Index]));

			std::unordered_map<std::string, std::vector<std::string>> UserStorage;
			SqlExecQuery(Database, Query.c_str(), (void*)&UserStorage);

			Notifications += fmt::format(NotificationTemplate, fmt::arg("user_img", UserStorage["user_img"][0]),
				fmt::arg("username", UserStorage["username"][0]),
				fmt::arg("role", NotificationStorage["role"][Index]),
				fmt::arg("response", NotificationStorage["response"][Index]));
		}


		std::string Data = fmt::format(FileTemplate, fmt::arg("notifications", Notifications));

		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/member_request"))
	{
		std::string FileTemplate = "<h3 class='group_title'>Requests</h3> {requests}";

		void* FileMemory = 0;

		int32 FileSize;

		FileMemory = ReadFileToBuffer((char*)"mount/templates/member_request_template.html", &FileSize);

		if (!FileMemory)
		{
			printf("Failed To read Profile file\n");
			return(-1);
		}

		std::string RequestTemplate((char*)FileMemory);
		ReleaseFileBuffer(FileMemory);

		std::string ProjectId = (*User->UrlArgs)["id"];

		std::string Query = "select * from projectrequests{projectid};";
		Query = fmt::format(Query, fmt::arg("projectid", ProjectId));

		SqlExecQuery(Database, Query.c_str(), 0);

		std::unordered_map<std::string, std::vector<std::string>> RequestStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&RequestStorage);

		std::string Requests;

		for (int32 Index = 0; Index < RequestStorage["id"].size(); ++Index)
		{
			Query = "select * from user where userid={userid};";
			Query = fmt::format(Query, fmt::arg("userid", RequestStorage["userid"][Index]));

			
			std::unordered_map<std::string, std::vector<std::string>> UserStorage;
			SqlExecQuery(Database, Query.c_str(), (void*)&UserStorage);


			Requests += fmt::format(RequestTemplate, fmt::arg("user_img", UserStorage["user_img"][0]),
				fmt::arg("username", UserStorage["username"][0]),
				fmt::arg("role", RequestStorage["role"][Index]),
				fmt::arg("message", RequestStorage["message"][Index]),
				fmt::arg("id", ProjectId),
				fmt::arg("requestid", RequestStorage["id"][Index]));
		}

		std::string Data = fmt::format(FileTemplate, fmt::arg("requests", Requests));

		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", Data.c_str());

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/action_request"))
	{
		json_t* UserId = json_object_get(User->Cookie, "user_id");
		std::string UserIdString(json_string_value(UserId));

		std::string Response = (*User->UrlArgs)["response"];
		std::string ProjectId = (*User->UrlArgs)["id"];
		std::string RequestId = (*User->UrlArgs)["requestid"];

		std::string Query = "select * from projectrequests{id} where id={requestid};";
		Query = fmt::format(Query, fmt::arg("requestid", RequestId), fmt::arg("id", ProjectId));

		printf("Request get\n");

		std::unordered_map<std::string, std::vector<std::string>> RequestStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&RequestStorage);

		Query = "select * from projects where id={projectid};";
		Query = fmt::format(Query, fmt::arg("projectid", ProjectId));

		printf("project get\n");

		std::unordered_map<std::string, std::vector<std::string>> ProjectStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&ProjectStorage);

		Query = "insert into requests{userid} (userid, title, role, status) values({userid}, '{title}', '{role}', '{status}');";
		Query = fmt::format(Query, fmt::arg("userid", ProjectStorage["userid"][0]),
			fmt::arg("title", ProjectStorage["title"][0]), fmt::arg("role", RequestStorage["role"][0]),
			fmt::arg("status", Response));

		SqlExecQuery(Database, Query.c_str(), 0);

		printf("Request get\n");

		Query = "select * from requests{userid} where title='{title}';";
		Query = fmt::format(Query,
			fmt::arg("title", ProjectStorage["title"][0]), fmt::arg("userid", UserIdString));

		std::unordered_map<std::string, std::vector<std::string>> Storage;
		SqlExecQuery(Database, Query.c_str(), (void*)&Storage);
		
		if (!strccmp(Response.c_str(), "Accepted"))
		{

			json_error_t JsonError;
			json_t* Root = json_loads(ProjectStorage["team"][0].c_str(), 0, &JsonError);

			json_t* Team = json_object_get(Root, "team");

			json_t* Obj = json_object();

			json_t* NewId = json_string(UserIdString.c_str());

			json_object_set_new(Obj, "id", NewId);

			json_t* NewRole = json_string(RequestStorage["role"][0].c_str());

			json_object_set_new(Obj, "role", NewRole);

			json_t* NewPer = json_string("0");

			json_object_set_new(Obj, "completion", NewPer);

			auto CurrentTime = std::chrono::system_clock::now();
			auto TimeNow = std::chrono::system_clock::to_time_t(CurrentTime);
			std::tm* LocalTime = std::localtime(&TimeNow);
			std::ostringstream Stream;
			Stream << std::put_time(LocalTime, "%d, %m, %Y");

			std::string Time = Stream.str();

			json_t* NewTimestamp = json_string(Time.c_str());

			json_object_set_new(Obj, "timestamp", NewTimestamp);

			json_array_append(Team, Obj);

			const char* json = json_dumps(Root, 0);

			std::string Result(json);


			json_decref(Root);

			std::string UpdatedTeam = Result;

			printf("New team:%s\n", UpdatedTeam.c_str());

			Query = "update projects set team='{update}' where id={projectid};";
			Query = fmt::format(Query, fmt::arg("update", UpdatedTeam), fmt::arg("projectid", ProjectId));
			SqlExecQuery(Database, Query.c_str(), 0);

		}

		Query = "delete from projectrequests{id} where id={requestid};";
		Query = fmt::format(Query, fmt::arg("requestid", RequestId), fmt::arg("id", ProjectId));

		SqlExecQuery(Database, Query.c_str(), 0);

		printf("Request deleted\n");

		Query = "insert into notifications{userid} (refid, type) values({refid}, 'status');";
		Query = fmt::format(Query, fmt::arg("userid", UserIdString),
			fmt::arg("refid", Storage["id"][0]));

		SqlExecQuery(Database, Query.c_str(), 0);

		printf("notification inseted\n");
		


		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", "");

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);
	}
	else if (!strccmp(User->Route, "/delete_member"))
	{
		std::string UserId = (*User->UrlArgs)["id"];
		std::string RRole = (*User->UrlArgs)["role"];
		std::string ProjectId = (*User->UrlArgs)["projectid"];

		std::string Query = "select * from projects where id={projectid};";
		Query = fmt::format(Query, fmt::arg("projectid", ProjectId));

		std::unordered_map<std::string, std::vector<std::string>> ProjectStorage;
		SqlExecQuery(Database, Query.c_str(), (void*)&ProjectStorage);

		if (ProjectStorage.empty())
		{
			printf("Project Empty\n");
		}
		json_error_t JsonError;
		json_t* Root = json_loads(ProjectStorage["team"][0].c_str(), 0, &JsonError);

		json_t* Team = json_object_get(Root, "team");

		int32 TeamIndex;
		json_t* TeamValue;

		std::string Members;

		int32 Index = -1;

		printf("Member Fetch\n");

		json_array_foreach(Team, TeamIndex, TeamValue)
		{
			json_t* Role = json_object_get(TeamValue, "role");
			std::string MemberRole(json_string_value(Role));
			json_decref(Role);

			json_t* Id = json_object_get(TeamValue, "id");
			std::string MemberId(json_string_value(Id));
			json_decref(Id);

			if(!strccmp(MemberId.c_str(), UserId.c_str()) && !strccmp(MemberRole.c_str(), RRole.c_str()))
			{
				Index = TeamIndex;
			}

		}

		printf("Index GEt%d\n",Index);

		if (Index != -1)
		{
			if (!Team)
			{
				printf("Team is EMpty\n");
			}

			if (!Root)
			{
				printf("Root is EMpty\n");
			}

			json_array_remove(Team, Index);

			const char* json = json_dumps(Root, 0);

			if (!json)
			{
				printf("Json EMpty%s\n", json);
			}

			std::string Result(json);

			printf("Index:%d\n", Index);

			json_decref(Root);

			std::string UpdatedTeam = Result;

			printf("New team:%s\n", UpdatedTeam.c_str());

			Query = "update projects set team='{update}' where id={projectid};";
			Query = fmt::format(Query, fmt::arg("update", UpdatedTeam), fmt::arg("projectid", ProjectId));
			SqlExecQuery(Database, Query.c_str(), 0);
		}

		printf("Done\n");

		n = LWS_WRITE_HTTP_FINAL;
		p += lws_snprintf((char*)p, lws_ptr_diff_size_t(end, p), "%s", "");

		if (lws_write(Wsi, (uint8_t*)start, lws_ptr_diff_size_t(p, start), (enum lws_write_protocol)n) !=
			lws_ptr_diff(p, start))
			return(1);

		if (lws_http_transaction_completed(Wsi))
			return(-1);

		return(0);

	}

	return(1);
}

static sqlite3* Database = 0;

static int32
http_callback(lws* Wsi, lws_callback_reasons Reason,
	void* User, void* In, size_t Len)
{
	SessionData* UserSession = (SessionData*)User;

	switch (Reason)
	{
	    case LWS_CALLBACK_FILTER_HTTP_CONNECTION:
	    {
		    //TODO: Check For Connection to be filtered
			return(0);
	    }

	    case LWS_CALLBACK_HTTP:
		{
			UserSession->ReqVerb = NONE;
			UserSession->ValidCreds = false;
			UserSession->Cookie = 0;

			if (UserSession->Cookies)
				UserSession->Cookies->clear();

			if (UserSession->UrlArgs)
				UserSession->UrlArgs->clear();

			strcpy(UserSession->Route, (char*)In);

			if (lws_hdr_total_length(Wsi, WSI_TOKEN_POST_URI))
			{
				UserSession->ReqVerb = POST;
			}
			else if (lws_hdr_total_length(Wsi, WSI_TOKEN_GET_URI))
			{
				UserSession->ReqVerb = GET;
			}

			if (UserSession->ReqVerb == GET)
			{
				if (lws_hdr_total_length(Wsi, WSI_TOKEN_HTTP_URI_ARGS))
				{
					UserSession->UrlArgs = new std::unordered_map<std::string, std::string>;
					ParseUrlArgs(Wsi, UserSession);
				}

			}

			if (lws_hdr_total_length(Wsi, WSI_TOKEN_HTTP_COOKIE))
			{
				UserSession->Cookies = new std::unordered_map<std::string, std::string>;
				ParseCookies(Wsi, UserSession->Cookies, CookieStrings, CookieStringsSize);
			}

			if (UserSession->Cookies)
			{
				if (UserSession->Cookies->find("Auth") != UserSession->Cookies->end())
				{

					PyObject* Args = 0, * Value = 0;

					if (PyCallable_Check(Base64ToStringModule))
					{

						Args = PyTuple_New(1);
						Value = PyUnicode_FromStringAndSize((*UserSession->Cookies)["Auth"].c_str(), (*UserSession->Cookies)["Auth"].size());
						PyTuple_SetItem(Args, 0, Value);

						Value = PyObject_CallObject(Base64ToStringModule, Args);
					}

					if (Value)
					{
						json_error_t JsonError;
						std::string JsonString(PyUnicode_AsUTF8(Value));
						UserSession->Cookie = json_loads(JsonString.c_str(), 0, &JsonError);

						if (UserSession->Cookie)
						{

							json_t* UserId = json_object_get(UserSession->Cookie, "user_id");
							std::string QueryFmt = "select * from user where userid={userid};";
							std::string UserIdString(json_string_value(UserId));
							
							printf("USerID : %s\n", UserIdString.c_str());
							std::string Query = fmt::format(QueryFmt, fmt::arg("userid", UserIdString));
							std::unordered_map<std::string, std::vector<std::string>> Storage;
							SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

							if (!Storage["userid"].empty())
							{
								UserSession->ValidCreds = true;
								printf("Valid Cred\n");
							}
							else
							{
								printf("not Valid Cred\n");
							}
						}

					}
					else
					{
						PyErr_Print();
						fprintf(stderr, "Return Error\n");
					}

					Py_DECREF(Args);
					Py_DECREF(Value);
				}
			}

			printf("Request: %s, Route: %s\n", VerbString[UserSession->ReqVerb], UserSession->Route);

			return(ParseRequest(Wsi, UserSession, 0, Database));
		}

		case LWS_CALLBACK_HTTP_WRITEABLE:
		{

			return(WriteResponse(Wsi, UserSession, Database));
		}

		case LWS_CALLBACK_HTTP_BODY:
		{
			if (!UserSession->PostParser) 
			{
				CreatePostParser(Wsi, UserSession);

				if (!UserSession->PostParser)
				{
					return(-1);
				}
			}

			if (lws_spa_process(UserSession->PostParser, (const char*)In, (int)Len))
				return(-1);

			return(0);
		}

		case LWS_CALLBACK_HTTP_BODY_COMPLETION:
		{
			lws_spa_finalize(UserSession->PostParser);

			std::unordered_map<std::string, std::string> Data;

			GetPostData(UserSession, &Data);

			return(ParseRequest(Wsi, UserSession, &Data, Database));
		}


		case LWS_CALLBACK_HTTP_DROP_PROTOCOL:
		{

			if (UserSession->UrlArgs)
			{
				delete UserSession->UrlArgs;
			}

			if (UserSession->Cookies)
			{
				delete UserSession->Cookies;
			}

			if (UserSession->PostParser)
			{
				lws_spa_destroy(UserSession->PostParser);
			}

			if (UserSession->Cookie)
			{
				json_decref(UserSession->Cookie);
			}

			return(0);
		}

		default:
		{
			break;
		}
	}

	return lws_callback_http_dummy(Wsi, Reason, User, In, Len);
}


int main(int argc, char* argv[]) 
{
	lws_context_creation_info ContextInfo = {};
	lws_context* LWSContext = 0;
	int32 LWSLogLevel = LLL_USER | LLL_ERR | LLL_WARN | LLL_NOTICE;

	const char* DatabaseName = "database.db";

	signal(SIGINT, SigintHandler);

	lws_set_log_level(LWSLogLevel, 0);

	ContextInfo.options = LWS_SERVER_OPTION_DO_SSL_GLOBAL_INIT |
		                  LWS_SERVER_OPTION_EXPLICIT_VHOSTS;

	ContextInfo.ssl_cert_filepath = "localhost.crt";
	ContextInfo.ssl_private_key_filepath = "localhost.key";

	LWSContext = lws_create_context(&ContextInfo);

	if (!LWSContext)
	{
		printf("Failed to Create LWS Context\n");

		return(1);
	}

	lws_protocols HttpProtocol = {};
	HttpProtocol.name = "http";
	HttpProtocol.callback = http_callback;
	HttpProtocol.per_session_data_size = sizeof(SessionData);


	const lws_protocols* PProtocols[] = { 
		                          &HttpProtocol,
								  0
	};

	lws_http_mount Mount = {};
	Mount.mountpoint = "/";
	Mount.mountpoint_len = 1;
	Mount.origin = "./mount";
	Mount.def = "index.html";
	Mount.origin_protocol = LWSMPRO_FILE;

	lws_protocol_vhost_options PHeader[] = { 
		{0, 0, "referrer-policy:", "strict-origin-when-cross-origin"},
		{&PHeader[0], 0, "x-xss-protection:", "1; mode=block"},
		{&PHeader[1], 0, "x-content-type-options:", "nosniff"},
		{&PHeader[2], 0, "content-security-policy:", "default-src 'self'; "
					                                 "img-src 'self' https://images.unsplash.com https://randomuser.me https://avatars.githubusercontent.com; "
					                                 "script-src 'self' 'unsafe-eval' 'unsafe-inline' https://cdn.jsdelivr.net; "
					                                 "style-src-elem 'unsafe-inline' 'self' https://fonts.googleapis.com https://a.fsdn.com https://cdn.jsdelivr.net;"
					                                 "font-src 'self' https://fonts.googleapis.com https://fonts.gstatic.com https://a.fsdn.com; "
					                                 "style-src 'unsafe-inline' https://fonts.googleapis.com; "
					                                 "connect-src 'self'; "
					                                 "frame-ancestors 'self'; "
					                                 "base-uri 'none'; "
					                                 "form-action  'self';"}
	};

	
	ContextInfo.port = 7681;
	ContextInfo.pprotocols = PProtocols;
	ContextInfo.mounts = &Mount;
	ContextInfo.vhost_name = "http";
	ContextInfo.headers = PHeader;
	ContextInfo.vhost_name = "localhost";

	lws_vhost* vHost = lws_create_vhost(LWSContext, &ContextInfo);

	if (!vHost)
	{
		printf("failed to create vhost\n");
		lws_context_destroy(LWSContext);

		return(1);
	}

	int32 ReturnCode;
	ReturnCode = sqlite3_open(DatabaseName, &Database);

	if (ReturnCode) {
		fprintf(stderr, "Can't open %s: %s\n", DatabaseName, sqlite3_errmsg(Database));
		sqlite3_close(Database);

		lws_context_destroy(LWSContext);

		return(1);
	}


	Py_Initialize();

	PyObject* GitAuthName = 0;

	GitAuthName = PyUnicode_DecodeFSDefaultAndSize("GitAuthModules", 14);

	if (!GitAuthName)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Decode gitauth file\n");

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}

	GitPyModules = PyImport_Import(GitAuthName);
	Py_DECREF(GitAuthName);

	if (!GitPyModules)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Load Python Git Modules\n");

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}


	GitPyTokenModule = PyObject_GetAttrString(GitPyModules, "GetAuthToken");

	if (!GitPyTokenModule)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Load Python Git GetAuthToken Module\n");

		Py_DECREF(GitPyModules);

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}

	GitPyDataModule = PyObject_GetAttrString(GitPyModules, "GetUserData");

	if (!GitPyDataModule)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Load Python Git GitPyData Module\n");

		Py_XDECREF(GitPyTokenModule);
		Py_DECREF(GitPyModules);

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}

	Base64ToStringModule = PyObject_GetAttrString(GitPyModules, "base64_to_utf8");

	if (!Base64ToStringModule)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Load Python Git B64ToUtf8 Module\n");

		Py_XDECREF(GitPyDataModule);
		Py_XDECREF(GitPyTokenModule);
		Py_DECREF(GitPyModules);

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}

	GetCookieModule = PyObject_GetAttrString(GitPyModules, "GetCookieBase64");

	if (!GetCookieModule)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Load Python Git Utf8To64 Module\n");

		Py_XDECREF(Base64ToStringModule);
		Py_XDECREF(GitPyDataModule);
		Py_XDECREF(GitPyTokenModule);
		Py_DECREF(GitPyModules);

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}

	GitPyRepoDataModule = PyObject_GetAttrString(GitPyModules, "GetReposData");

	if (!GitPyRepoDataModule)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Load Python Git GitPyRepoData Module\n");

		Py_XDECREF(GetCookieModule);
		Py_XDECREF(Base64ToStringModule);
		Py_XDECREF(GitPyDataModule);
		Py_XDECREF(GitPyTokenModule);
		Py_DECREF(GitPyModules);

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}

	BinaryToBase64 = PyObject_GetAttrString(GitPyModules, "binary_to_base64");

	if (!BinaryToBase64)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Load Python Git GitPyRepoData Module\n");

		Py_XDECREF(GitPyRepoDataModule);
		Py_XDECREF(GetCookieModule);
		Py_XDECREF(Base64ToStringModule);
		Py_XDECREF(GitPyDataModule);
		Py_XDECREF(GitPyTokenModule);
		Py_DECREF(GitPyModules);

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}

	GitPyRepoTreeModule = PyObject_GetAttrString(GitPyModules, "GetRepoTree");

	if (!GitPyRepoTreeModule)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Load Python Git GitPyRepoData Module\n");

		Py_XDECREF(BinaryToBase64);
		Py_XDECREF(GitPyRepoDataModule);
		Py_XDECREF(GetCookieModule);
		Py_XDECREF(Base64ToStringModule);
		Py_XDECREF(GitPyDataModule);
		Py_XDECREF(GitPyTokenModule);
		Py_DECREF(GitPyModules);

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}

	GitPyFileContent = PyObject_GetAttrString(GitPyModules, "GetFileContent");

	if (!GitPyFileContent)
	{
		PyErr_Print();
		fprintf(stderr, "Can't Load Python Git GitPyRepoData Module\n");

		Py_XDECREF(GitPyRepoTreeModule);
		Py_XDECREF(BinaryToBase64);
		Py_XDECREF(GitPyRepoDataModule);
		Py_XDECREF(GetCookieModule);
		Py_XDECREF(Base64ToStringModule);
		Py_XDECREF(GitPyDataModule);
		Py_XDECREF(GitPyTokenModule);
		Py_DECREF(GitPyModules);

		if (Py_FinalizeEx() < 0) {
			PyErr_Print();
			fprintf(stderr, "Error While Closing Python\n");
		}

		sqlite3_close(Database);
		lws_context_destroy(LWSContext);
		return(1);
	}

	//PopulateRegex;
	std::string Query = "select * from projects;";
	std::unordered_map<std::string, std::vector<std::string>> Storage;
	SqlExecQuery(Database, Query.c_str(), (void*)&Storage);

	for (int32 Index = 0; Index < Storage["id"].size(); ++Index)
	{
		ProjectData Data;
		Data.Id = Storage["id"][Index];
		Data.Status = atoi(Storage["status"][Index].c_str());
		Data.Visiblity = atoi(Storage["visibility"][Index].c_str());
		Data.Title = Storage["title"][Index];
		Data.UserId = Storage["userid"][Index];

		std::string Tags;
		json_t* Root;
		json_error_t JsonError;
		Root = json_loads(Storage["position"][Index].c_str(), 0, &JsonError);

		const char* Key;
		json_t* TagsArray;
		json_object_foreach(Root, Key, TagsArray)
		{
			std::string SectionTags;

			int32 TagIndex;
			json_t* TagValue;
			json_array_foreach(TagsArray, TagIndex, TagValue)
			{
				std::string Tag = json_string_value(TagValue);
				SectionTags += Tag;
				SectionTags += " ";
			}
			Tags += SectionTags;
			Tags += " ";
		}

		json_decref(Root);
		Data.Tags = Tags;

		RegexProjects.push_back(Data);
	}

	int32 ServiceCode = 0;

	while (ServiceCode >= 0 && !Interrupted)
	{
		ServiceCode = lws_service(LWSContext, 0);
	}


	Py_XDECREF(GitPyFileContent);
	Py_XDECREF(GitPyRepoTreeModule);
	Py_XDECREF(BinaryToBase64);
	Py_XDECREF(GitPyRepoDataModule);
	Py_XDECREF(GetCookieModule);
	Py_XDECREF(Base64ToStringModule);
	Py_XDECREF(GitPyTokenModule);
	Py_XDECREF(GitPyDataModule);
	Py_DECREF(GitPyModules);

	if (Py_FinalizeEx() < 0) {
		PyErr_Print();
		fprintf(stderr, "Error While Closing Python\n");
	}

	sqlite3_close(Database);
	lws_context_destroy(LWSContext);

	return(0);
}
