

var project_option_status = document.getElementById("project_option_status_btn");
var project_option_skill = document.getElementById("project_option_skill_btn");
var project_option_status_option = document.getElementById("project_option_status_options");
var project_option_skill_option = document.getElementById("project_option_skill_options");
var status_clicked = false;
var skill_clicked = false;

project_option_status.addEventListener('click', () => {

    status_clicked = !status_clicked;

    if(status_clicked)
    {
        project_option_status.innerText = "expand_less";
        project_option_status_option.style.display = "block";
    }
    else
    {
        project_option_status.innerText = "expand_more";
        project_option_status_option.style.display = "none";
    }
});


project_option_skill.addEventListener('click', () => {

    skill_clicked = !skill_clicked;

    if(skill_clicked)
    {
        project_option_skill.innerText = "expand_less";
        project_option_skill_option.style.display = "block";
    }
    else
    {
        project_option_skill.innerText = "expand_more";
        project_option_skill_option.style.display = "none";
    }
});
