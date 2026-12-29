#include "vn_script.hpp"

#include "vn_commands.hpp"
#include "helpers/transformation.hpp"
#include "tree/typeof.hpp"
#include "common/trace.hpp"
#include "common/read_args.hpp"
#include "tree/type_data.hpp"
#include "tree/misc.hpp"
#include "tree/scope.hpp"
#include "tree/node_names.hpp"
#include "vn_step.hpp"
#include "vn_actions.hpp"
#include "agents/embedded_scr_agent.hpp"
#include "vn/lang/vn_lang.ypp.hpp"
#include "vn/lang/vn_lang.lpp.hpp"
#include "vn/lang/vn_lang.location.hpp"
#include "vn_recogniser.hpp"
#include "post_pass.hpp"

#include <iostream>
#include <fstream>
#include <filesystem>

#define ELIMINATE_STEP_NUMBER

using namespace VN;

//////////////////////////// VNSoftStep ///////////////////////////////

VNSoftStep::VNSoftStep( wstring step_name_, bool lowering_for_render_ ) :
	step_name( step_name_ ),
	lowering_for_render( lowering_for_render_ )
{	
}


string VNSoftStep::GetName() const
{
	return ToASCII(step_name);
}


bool VNSoftStep::IsLoweringForRenderStep() const
{
	return lowering_for_render;
}

//////////////////////////// VNScript ///////////////////////////////

VNScript::VNScript( vector< shared_ptr<VN::VNStep> > *sequence_ ) :
	sequence(sequence_)
{
}


void VNScript::SetLoweringForRenderStep()
{
	lowering_for_render = true;
}


wstring VNScript::StepNameFromPath(string spath) const
{
	filesystem::path path( spath );
	wstring basename = path.replace_extension().filename().wstring();
	string ascii_basename = ToASCII(basename);
#ifdef ELIMINATE_STEP_NUMBER
	int s;
	char c;
	int n = sscanf( ascii_basename.c_str(), "%003d-%c", &s, &c );
	if( n==2 )
		basename = basename.substr(4);
#endif
	// For now, basename without step number is the step name
	return basename;
}


void VNScript::AddStep(const VN::ScriptKit &kit, TreePtr<Node> stem)
{
	PostPass pp;    
	stem = pp.Run( stem );

	wstring stepname = StepNameFromPath(kit.script_filepath);
	ASSERT(!used_script_filepath)
	      ("Tried to create a second step with the same name (`%s' from the name of the .vn file)", ToASCII(stepname).c_str());

	auto step = make_shared<VNSoftStep>(stepname, lowering_for_render);
	step->Configure(VNStep::COMPARE_REPLACE, stem);
	kit.step_sequence->push_back( step );
	used_script_filepath = true;
}


void VNScript::ProcessVNPath( string spath )
{
	filesystem::path path(spath);
	if( filesystem::is_directory(path) )
	{
		set<string> ss;
		for( const filesystem::directory_entry &entry : filesystem::directory_iterator(path) )
			ss.insert(entry.path()); // These won't be sorted (this isn't "ls")
		// Process the steps in lexicographical order so they can be prefixed with 000-, 001- etc
		for( string s : ss )
			ProcessVNPath( s );
	}
	else if( filesystem::is_regular_file(path) )
	{
		ProcessVNFile(spath);
	}
	else
	{
		ASSERT(false)("Cannot open path: ")(spath);
	}
}


void VNScript::ProcessVNFile(string spath)
{
	if( !ReadArgs::trace_quiet )
		fprintf(stderr, "Parsing %s\n", spath.c_str()); 
		
	Command::List script = ParseFile(spath);
	RunScript( spath, script );
}


Command::List VNScript::ParseFile(string spath)
{
	// The flow is scanner -> recogniser <-> parser -> actions
	VNLangActions actions;
	VNLangRecogniser recogniser(&actions);
	YY::VNLangScanner scanner(&recogniser, reflex::Input(), std::cerr);
	YY::VNLangParser parser(scanner, &actions, &recogniser);
	
	// Set up the scanner
    FILE *file = fopen(spath.c_str(), "r");
    ASSERT(file != NULL)("Cannot open VN file: ")(spath);
    scanner.in(file);
    scanner.filename = spath;    
    
    // Do the parse
    parser.set_debug_level( ReadArgs::trace_bison ? 1 : 0 );
    int pr = parser.parse();        
    if( pr != EXIT_SUCCESS ) 
		exit(pr); // An error was already reported so an assert fail here would look like a knock-on error
    
    VNLangRecogniser::CommandDesignations cd = recogniser.CompleteFile();
   	wstring stepname = StepNameFromPath(spath);
   	if( cd.contains(stepname) )
   	{
		// Got a command designation with the desired name
		ASSERT( actions.top_level_commands.empty() );
		return cd.at(stepname)->GetCommands();
	}

	// Got top-level commands
    return actions.top_level_commands;    
}


void VNScript::RunScript( string spath, Command::List script )
{
	used_script_filepath = false; // got a new path
	VN::ScriptKit kit{ this, sequence, spath };
	for( shared_ptr<Command> c : script )
	{
		c->Execute(kit);
	}
}
